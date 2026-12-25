#pragma once

// Shuttleforge framework: script bytecode VM + mod sandbox
// (2026-12-25, clean-room software layer).
//
// Complements, does not replace: editor/script_runner.h (line-based
// editor operation scripts), core/plugin.h (static native plugin
// manifests, no dynamic loading), framework/logic.h (data-driven
// rules; its header deferred a script layer to a later ruling),
// and the Rust C ABI route (docs/design/RUST_SUPPORT_SPEC.md) --
// this VM is the sandboxed in-engine scripting/mod path, Rust is
// the native extension path; they do not conflict.
//
// Model, stated plainly:
//  * Stack machine over an in-memory Chunk produced by the text
//    assembler below. No external code files are loaded or
//    executed by this layer; a host may read text itself and hand
//    it to assemble(), that decision and its provenance are the
//    host's.
//  * Values: nil / bool / int64 / double / string / array / table.
//    Arrays and tables are shared_ptr reference-counted (aliasing
//    is observable, assignment copies the reference). There is NO
//    cycle collector: a table that (transitively) contains itself
//    leaks until process end. Equality and stringify are
//    depth-limited so cycles cannot hang the host.
//  * Deterministic: no random/time/environment builtins. Anything
//    nondeterministic must be injected by the host as a host
//    function, where it is visible in the permission surface.
//  * Safety limits are traps, not crashes: instruction budget
//    (per run() call, i.e. per tick), call-depth limit, operand
//    stack limit, integer overflow, division by zero, index and
//    type errors all return named Trap values; the host keeps
//    running. This is a resource/robustness sandbox, NOT a
//    security audit and NOT a proof against a malicious chunk
//    crafted at the bytecode level (chunks are host-produced).
//  * Mods: a manifest declares id/version/engine range/
//    dependencies/permissions/host-API groups. The VM enforces
//    the permission gate on every host call; each mod instance
//    owns an isolated VM (own globals, own host registry view),
//    so mods cannot see each other's globals through this layer.

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace wf::script {

// ---------------------------------------------------------------- values

struct Nil {
  bool operator==(const Nil&) const { return true; }
};

struct Value;
using Array = std::vector<Value>;
using Table = std::map<std::string, Value>;  // ordered: deterministic

struct Value {
  std::variant<Nil, bool, std::int64_t, double, std::string,
               std::shared_ptr<Array>, std::shared_ptr<Table>>
      data = Nil{};

  Value() = default;
  Value(Nil) {}
  Value(bool v) : data(v) {}
  Value(std::int64_t v) : data(v) {}
  Value(int v) : data(static_cast<std::int64_t>(v)) {}
  Value(double v) : data(v) {}
  Value(const char* v) : data(std::string(v)) {}
  Value(std::string v) : data(std::move(v)) {}
  Value(std::shared_ptr<Array> v) : data(std::move(v)) {}
  Value(std::shared_ptr<Table> v) : data(std::move(v)) {}

  static Value array(std::vector<Value> items = {}) {
    return Value(std::make_shared<Array>(std::move(items)));
  }
  static Value table() { return Value(std::make_shared<Table>()); }

  bool is_nil() const { return std::holds_alternative<Nil>(data); }
  bool is_bool() const { return std::holds_alternative<bool>(data); }
  bool is_int() const { return std::holds_alternative<std::int64_t>(data); }
  bool is_double() const { return std::holds_alternative<double>(data); }
  bool is_number() const { return is_int() || is_double(); }
  bool is_string() const { return std::holds_alternative<std::string>(data); }
  bool is_array() const {
    return std::holds_alternative<std::shared_ptr<Array>>(data);
  }
  bool is_table() const {
    return std::holds_alternative<std::shared_ptr<Table>>(data);
  }

  bool as_bool() const { return std::get<bool>(data); }
  std::int64_t as_int() const { return std::get<std::int64_t>(data); }
  double as_double() const {
    return is_int() ? static_cast<double>(as_int()) : std::get<double>(data);
  }
  const std::string& as_string() const { return std::get<std::string>(data); }
  const std::shared_ptr<Array>& as_array() const {
    return std::get<std::shared_ptr<Array>>(data);
  }
  const std::shared_ptr<Table>& as_table() const {
    return std::get<std::shared_ptr<Table>>(data);
  }

  // Lua-like truthiness: only nil and false are falsy.
  bool truthy() const { return !(is_nil() || (is_bool() && !as_bool())); }

  const char* type_name() const {
    if (is_nil()) return "nil";
    if (is_bool()) return "bool";
    if (is_int()) return "int";
    if (is_double()) return "double";
    if (is_string()) return "string";
    if (is_array()) return "array";
    return "table";
  }
};

inline bool values_equal(const Value& a, const Value& b, int depth = 0) {
  if (depth > 32) return false;  // cycle guard: not equal, never hang
  if (a.is_number() && b.is_number()) {
    if (a.is_int() && b.is_int()) return a.as_int() == b.as_int();
    return a.as_double() == b.as_double();
  }
  if (a.data.index() != b.data.index()) return false;
  if (a.is_nil()) return true;
  if (a.is_bool()) return a.as_bool() == b.as_bool();
  if (a.is_string()) return a.as_string() == b.as_string();
  if (a.is_array()) {
    const auto& x = *a.as_array();
    const auto& y = *b.as_array();
    if (x.size() != y.size()) return false;
    for (std::size_t i = 0; i < x.size(); ++i)
      if (!values_equal(x[i], y[i], depth + 1)) return false;
    return true;
  }
  const auto& x = *a.as_table();
  const auto& y = *b.as_table();
  if (x.size() != y.size()) return false;
  for (const auto& [k, v] : x) {
    auto it = y.find(k);
    if (it == y.end() || !values_equal(v, it->second, depth + 1)) return false;
  }
  return true;
}

inline std::string value_to_string(const Value& v, int depth = 0) {
  if (depth > 8) return "...";
  if (v.is_nil()) return "nil";
  if (v.is_bool()) return v.as_bool() ? "true" : "false";
  if (v.is_int()) return std::to_string(v.as_int());
  if (v.is_double()) {
    std::ostringstream os;
    os.precision(17);
    os << v.as_double();
    return os.str();
  }
  if (v.is_string()) return v.as_string();
  std::ostringstream os;
  if (v.is_array()) {
    os << '[';
    bool first = true;
    for (const auto& e : *v.as_array()) {
      if (!first) os << ", ";
      first = false;
      os << value_to_string(e, depth + 1);
    }
    os << ']';
    return os.str();
  }
  os << '{';
  bool first = true;
  for (const auto& [k, e] : *v.as_table()) {
    if (!first) os << ", ";
    first = false;
    os << k << '=' << value_to_string(e, depth + 1);
  }
  os << '}';
  return os.str();
}

enum class ValueType { Any, Nil, Bool, Int, Double, Number, String, Array, Table };

inline bool type_matches(ValueType t, const Value& v) {
  switch (t) {
    case ValueType::Any: return true;
    case ValueType::Nil: return v.is_nil();
    case ValueType::Bool: return v.is_bool();
    case ValueType::Int: return v.is_int();
    case ValueType::Double: return v.is_double();
    case ValueType::Number: return v.is_number();
    case ValueType::String: return v.is_string();
    case ValueType::Array: return v.is_array();
    case ValueType::Table: return v.is_table();
  }
  return false;
}

inline const char* to_string(ValueType t) {
  switch (t) {
    case ValueType::Any: return "any";
    case ValueType::Nil: return "nil";
    case ValueType::Bool: return "bool";
    case ValueType::Int: return "int";
    case ValueType::Double: return "double";
    case ValueType::Number: return "number";
    case ValueType::String: return "string";
    case ValueType::Array: return "array";
    case ValueType::Table: return "table";
  }
  return "?";
}

// ---------------------------------------------------------------- chunk

enum class Op : std::uint8_t {
  Const,       // a = constant index
  Pop,
  Dup,
  LoadLocal,   // a = slot
  StoreLocal,  // a = slot
  LoadGlobal,  // a = global index
  StoreGlobal, // a = global index
  Add, Sub, Mul, Div, Mod, Neg,
  Eq, Ne, Lt, Le, Gt, Ge,
  And, Or, Not,
  Jump,          // a = target pc
  JumpIfFalse,   // a = target pc (pops)
  JumpIfTrue,    // a = target pc (pops)
  Call,          // a = function index, b = argc
  HostCall,      // a = host-name constant index, b = argc
  Ret,
  ArrayNew,      // a = element count (pops a, pushes array)
  ArrayGet,      // pop index, pop array, push element
  ArraySet,      // pop value, pop index, pop array, push array
  ArrayLen,      // pop array/string, push int length
  TableNew,
  TableGet,      // pop key(string), pop table, push value or nil
  TableSet,      // pop value, pop key, pop table, push table
};

struct Instr {
  Op op = Op::Pop;
  std::int32_t a = 0;
  std::int32_t b = 0;
};

struct Function {
  std::string name;
  std::int32_t entry = 0;   // pc of first instruction
  std::int32_t arity = 0;
  std::int32_t locals = 0;  // total local slots incl. parameters
};

struct Chunk {
  std::vector<Value> constants;          // scalars/strings only
  std::vector<Instr> code;
  std::vector<Function> functions;
  std::vector<std::string> globals;      // declared global names

  const Function* find_function(const std::string& name) const {
    for (const auto& f : functions)
      if (f.name == name) return &f;
    return nullptr;
  }
};

// ---------------------------------------------------------------- assembler
//
// Text format, one instruction per line, ';' or '#' comments:
//   .global <name>
//   .fn <name> <arity> <locals>
//   label:
//     const <int|double|"string"|true|false|nil>
//     load_local <i> | store_local <i>
//     load_global <name> | store_global <name>
//     pop | dup | add | sub | mul | div | mod | neg
//     eq | ne | lt | le | gt | ge | and | or | not
//     jump <label> | jump_if_false <label> | jump_if_true <label>
//     call <fn> <argc> | host <name> <argc> | ret
//     array_new <n> | array_get | array_set | array_len
//     table_new | table_get | table_set
//   .end
// Parameters occupy local slots [0, arity). Every path should end
// in ret; falling off a function is a named trap at run time.

enum class AsmErrorKind {
  None,
  Syntax,
  UnknownInstruction,
  UnknownLabel,
  UnknownFunction,
  UndeclaredGlobal,
  DuplicateFunction,
  DuplicateLabel,
  DuplicateGlobal,
  BadLiteral,
  LocalOutOfRange,
  ArityMismatch,
  UnterminatedFunction,
  OutsideFunction,
};

inline const char* to_string(AsmErrorKind k) {
  switch (k) {
    case AsmErrorKind::None: return "None";
    case AsmErrorKind::Syntax: return "Syntax";
    case AsmErrorKind::UnknownInstruction: return "UnknownInstruction";
    case AsmErrorKind::UnknownLabel: return "UnknownLabel";
    case AsmErrorKind::UnknownFunction: return "UnknownFunction";
    case AsmErrorKind::UndeclaredGlobal: return "UndeclaredGlobal";
    case AsmErrorKind::DuplicateFunction: return "DuplicateFunction";
    case AsmErrorKind::DuplicateLabel: return "DuplicateLabel";
    case AsmErrorKind::DuplicateGlobal: return "DuplicateGlobal";
    case AsmErrorKind::BadLiteral: return "BadLiteral";
    case AsmErrorKind::LocalOutOfRange: return "LocalOutOfRange";
    case AsmErrorKind::ArityMismatch: return "ArityMismatch";
    case AsmErrorKind::UnterminatedFunction: return "UnterminatedFunction";
    case AsmErrorKind::OutsideFunction: return "OutsideFunction";
  }
  return "?";
}

struct AsmError {
  AsmErrorKind kind = AsmErrorKind::None;
  int line = 0;  // 1-based
  std::string message;
};

struct AssembleResult {
  std::optional<Chunk> chunk;
  AsmError error;
  bool ok() const { return chunk.has_value(); }
};

namespace detail {

// Portable int64 overflow checks (MSVC has no
// __builtin_*_overflow). Return true on overflow; *out always
// receives the wrapped result, matching the builtin contract
// (callers trap on overflow and never consume *out then).
inline bool add_overflow_i64(std::int64_t x, std::int64_t y,
                             std::int64_t* out) {
  *out = static_cast<std::int64_t>(static_cast<std::uint64_t>(x) +
                                   static_cast<std::uint64_t>(y));
  constexpr std::int64_t kMax =
      std::numeric_limits<std::int64_t>::max();
  constexpr std::int64_t kMin =
      std::numeric_limits<std::int64_t>::min();
  return (y > 0 && x > kMax - y) || (y < 0 && x < kMin - y);
}

inline bool sub_overflow_i64(std::int64_t x, std::int64_t y,
                             std::int64_t* out) {
  *out = static_cast<std::int64_t>(static_cast<std::uint64_t>(x) -
                                   static_cast<std::uint64_t>(y));
  constexpr std::int64_t kMax =
      std::numeric_limits<std::int64_t>::max();
  constexpr std::int64_t kMin =
      std::numeric_limits<std::int64_t>::min();
  return (y < 0 && x > kMax + y) || (y > 0 && x < kMin + y);
}

inline bool mul_overflow_i64(std::int64_t x, std::int64_t y,
                             std::int64_t* out) {
  *out = static_cast<std::int64_t>(static_cast<std::uint64_t>(x) *
                                   static_cast<std::uint64_t>(y));
  if (x == 0 || y == 0) return false;
  constexpr std::int64_t kMax =
      std::numeric_limits<std::int64_t>::max();
  constexpr std::int64_t kMin =
      std::numeric_limits<std::int64_t>::min();
  if (x == -1) return y == kMin;
  if (y == -1) return x == kMin;
  // Division-based bound check; neither operand is 0/-1 here,
  // so kMin / -1 cannot occur.
  if (x > 0) {
    return y > 0 ? x > kMax / y : y < kMin / x;
  }
  return y > 0 ? x < kMin / y : x < kMax / y;
}

inline std::string trim(const std::string& s) {
  std::size_t b = 0, e = s.size();
  while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
  while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
  return s.substr(b, e - b);
}

inline bool is_ident(const std::string& s) {
  if (s.empty()) return false;
  if (!(std::isalpha(static_cast<unsigned char>(s[0])) || s[0] == '_'))
    return false;
  for (char c : s)
    if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '.'))
      return false;
  return true;
}

// Split a line into whitespace tokens, keeping "quoted strings"
// (with \" \\ \n escapes) as one token including the quotes.
inline std::vector<std::string> tokenize(const std::string& line) {
  std::vector<std::string> out;
  std::size_t i = 0;
  while (i < line.size()) {
    while (i < line.size() && std::isspace(static_cast<unsigned char>(line[i])))
      ++i;
    if (i >= line.size()) break;
    if (line[i] == ';' || line[i] == '#') break;
    std::string tok;
    if (line[i] == '"') {
      tok += line[i++];
      while (i < line.size() && line[i] != '"') {
        if (line[i] == '\\' && i + 1 < line.size()) {
          tok += line[i];
          tok += line[i + 1];
          i += 2;
        } else {
          tok += line[i++];
        }
      }
      if (i < line.size()) tok += line[i++];  // closing quote
    } else {
      while (i < line.size() &&
             !std::isspace(static_cast<unsigned char>(line[i])) &&
             line[i] != ';' && line[i] != '#')
        tok += line[i++];
    }
    out.push_back(tok);
  }
  return out;
}

inline std::optional<std::int64_t> parse_int_token(const std::string& s) {
  if (s.empty()) return std::nullopt;
  std::size_t i = (s[0] == '-' || s[0] == '+') ? 1 : 0;
  if (i >= s.size()) return std::nullopt;
  for (std::size_t j = i; j < s.size(); ++j)
    if (!std::isdigit(static_cast<unsigned char>(s[j]))) return std::nullopt;
  try {
    return std::stoll(s);
  } catch (...) {
    return std::nullopt;
  }
}

inline std::optional<Value> parse_literal(const std::string& tok) {
  if (tok == "nil") return Value(Nil{});
  if (tok == "true") return Value(true);
  if (tok == "false") return Value(false);
  if (tok.size() >= 2 && tok.front() == '"' && tok.back() == '"') {
    std::string out;
    for (std::size_t i = 1; i + 1 < tok.size(); ++i) {
      if (tok[i] == '\\' && i + 2 < tok.size()) {
        char n = tok[++i];
        if (n == 'n') out += '\n';
        else if (n == 't') out += '\t';
        else if (n == '"') out += '"';
        else if (n == '\\') out += '\\';
        else return std::nullopt;
      } else {
        out += tok[i];
      }
    }
    return Value(out);
  }
  if (auto iv = parse_int_token(tok)) return Value(*iv);
  // double: must look numeric and parse fully
  if (!tok.empty() &&
      (std::isdigit(static_cast<unsigned char>(tok[0])) || tok[0] == '-' ||
       tok[0] == '+' || tok[0] == '.')) {
    try {
      std::size_t used = 0;
      double d = std::stod(tok, &used);
      if (used == tok.size() && std::isfinite(d)) return Value(d);
    } catch (...) {
    }
  }
  return std::nullopt;
}

}  // namespace detail

inline AssembleResult assemble(const std::string& source) {
  AssembleResult result;
  Chunk chunk;
  auto fail = [&](AsmErrorKind kind, int line, std::string msg) {
    result.error = AsmError{kind, line, std::move(msg)};
    return result;
  };

  struct Fixup {
    std::size_t instr_index;
    std::string target;  // label or function name
    bool is_call;
    int line;
    std::int32_t argc;
  };
  std::vector<Fixup> fixups;
  std::map<std::string, std::int32_t> labels;      // per-function
  std::map<std::string, std::map<std::string, std::int32_t>> all_labels;
  std::set<std::string> function_names;
  std::map<std::string, std::int32_t> global_index;
  std::optional<Function> current;
  int current_fn_line = 0;

  auto add_const = [&](Value v) -> std::int32_t {
    chunk.constants.push_back(std::move(v));
    return static_cast<std::int32_t>(chunk.constants.size() - 1);
  };

  std::istringstream in(source);
  std::string raw;
  int line_no = 0;
  while (std::getline(in, raw)) {
    ++line_no;
    std::vector<std::string> tok = detail::tokenize(raw);
    if (tok.empty()) continue;
    const std::string& head = tok[0];

    if (head == ".global") {
      if (current)
        return fail(AsmErrorKind::Syntax, line_no,
                    ".global inside function; declare globals first");
      if (tok.size() != 2 || !detail::is_ident(tok[1]))
        return fail(AsmErrorKind::Syntax, line_no, "usage: .global <name>");
      if (global_index.count(tok[1]))
        return fail(AsmErrorKind::DuplicateGlobal, line_no,
                    "duplicate global '" + tok[1] + "'");
      global_index[tok[1]] =
          static_cast<std::int32_t>(chunk.globals.size());
      chunk.globals.push_back(tok[1]);
      continue;
    }
    if (head == ".fn") {
      if (current)
        return fail(AsmErrorKind::UnterminatedFunction, current_fn_line,
                    "function '" + current->name + "' missing .end");
      if (tok.size() != 4 || !detail::is_ident(tok[1]))
        return fail(AsmErrorKind::Syntax, line_no,
                    "usage: .fn <name> <arity> <locals>");
      auto arity = detail::parse_int_token(tok[2]);
      auto locals = detail::parse_int_token(tok[3]);
      if (!arity || !locals || *arity < 0 || *locals < *arity ||
          *locals > 1024)
        return fail(AsmErrorKind::Syntax, line_no,
                    "bad arity/locals (need 0<=arity<=locals<=1024)");
      if (function_names.count(tok[1]))
        return fail(AsmErrorKind::DuplicateFunction, line_no,
                    "duplicate function '" + tok[1] + "'");
      function_names.insert(tok[1]);
      current = Function{tok[1],
                         static_cast<std::int32_t>(chunk.code.size()),
                         static_cast<std::int32_t>(*arity),
                         static_cast<std::int32_t>(*locals)};
      current_fn_line = line_no;
      labels.clear();
      continue;
    }
    if (head == ".end") {
      if (!current)
        return fail(AsmErrorKind::OutsideFunction, line_no,
                    ".end without .fn");
      all_labels[current->name] = labels;
      chunk.functions.push_back(*current);
      current.reset();
      continue;
    }
    if (!current)
      return fail(AsmErrorKind::OutsideFunction, line_no,
                  "instruction outside function: '" + head + "'");

    // label definition, alone or prefixing an instruction
    std::size_t ti = 0;
    if (head.size() > 1 && head.back() == ':') {
      std::string name = head.substr(0, head.size() - 1);
      if (!detail::is_ident(name))
        return fail(AsmErrorKind::Syntax, line_no, "bad label '" + head + "'");
      if (labels.count(name))
        return fail(AsmErrorKind::DuplicateLabel, line_no,
                    "duplicate label '" + name + "' in '" + current->name +
                        "'");
      labels[name] = static_cast<std::int32_t>(chunk.code.size());
      ti = 1;
      if (tok.size() == 1) continue;
    }
    const std::string& op = tok[ti];
    auto arg = [&](std::size_t i) -> std::optional<std::string> {
      if (ti + i >= tok.size()) return std::nullopt;
      return tok[ti + i];
    };
    auto no_extra = [&](std::size_t nargs) {
      return tok.size() == ti + 1 + nargs;
    };
    auto emit = [&](Op o, std::int32_t a = 0, std::int32_t b = 0) {
      chunk.code.push_back(Instr{o, a, b});
    };

    static const std::map<std::string, Op> kSimple = {
        {"pop", Op::Pop},     {"dup", Op::Dup},     {"add", Op::Add},
        {"sub", Op::Sub},     {"mul", Op::Mul},     {"div", Op::Div},
        {"mod", Op::Mod},     {"neg", Op::Neg},     {"eq", Op::Eq},
        {"ne", Op::Ne},       {"lt", Op::Lt},       {"le", Op::Le},
        {"gt", Op::Gt},       {"ge", Op::Ge},       {"and", Op::And},
        {"or", Op::Or},       {"not", Op::Not},     {"ret", Op::Ret},
        {"array_get", Op::ArrayGet}, {"array_set", Op::ArraySet},
        {"array_len", Op::ArrayLen}, {"table_new", Op::TableNew},
        {"table_get", Op::TableGet}, {"table_set", Op::TableSet},
    };
    auto simple = kSimple.find(op);
    if (simple != kSimple.end()) {
      if (!no_extra(0))
        return fail(AsmErrorKind::Syntax, line_no,
                    "'" + op + "' takes no arguments");
      emit(simple->second);
    } else if (op == "const") {
      auto a = arg(1);
      if (!a || !no_extra(1))
        return fail(AsmErrorKind::Syntax, line_no, "usage: const <literal>");
      auto lit = detail::parse_literal(*a);
      if (!lit)
        return fail(AsmErrorKind::BadLiteral, line_no,
                    "bad literal '" + *a + "'");
      emit(Op::Const, add_const(*lit));
    } else if (op == "load_local" || op == "store_local") {
      auto a = arg(1);
      auto idx = a ? detail::parse_int_token(*a) : std::nullopt;
      if (!idx || !no_extra(1))
        return fail(AsmErrorKind::Syntax, line_no,
                    "usage: " + op + " <slot>");
      if (*idx < 0 || *idx >= current->locals)
        return fail(AsmErrorKind::LocalOutOfRange, line_no,
                    "local slot " + std::to_string(*idx) + " outside [0," +
                        std::to_string(current->locals) + ") in '" +
                        current->name + "'");
      emit(op == "load_local" ? Op::LoadLocal : Op::StoreLocal,
           static_cast<std::int32_t>(*idx));
    } else if (op == "load_global" || op == "store_global") {
      auto a = arg(1);
      if (!a || !no_extra(1))
        return fail(AsmErrorKind::Syntax, line_no, "usage: " + op + " <name>");
      auto it = global_index.find(*a);
      if (it == global_index.end())
        return fail(AsmErrorKind::UndeclaredGlobal, line_no,
                    "global '" + *a + "' not declared with .global");
      emit(op == "load_global" ? Op::LoadGlobal : Op::StoreGlobal, it->second);
    } else if (op == "jump" || op == "jump_if_false" ||
               op == "jump_if_true") {
      auto a = arg(1);
      if (!a || !no_extra(1) || !detail::is_ident(*a))
        return fail(AsmErrorKind::Syntax, line_no, "usage: " + op + " <label>");
      Op o = op == "jump" ? Op::Jump
             : op == "jump_if_false" ? Op::JumpIfFalse
                                     : Op::JumpIfTrue;
      fixups.push_back(Fixup{chunk.code.size(), *a, false, line_no, 0});
      // label scope is the enclosing function; stash function name in
      // the fixup target resolution below via entry range check.
      emit(o, -1);
      // remember which function this fixup belongs to by name prefix
      fixups.back().target = current->name + "\x1f" + *a;
    } else if (op == "call") {
      auto a = arg(1);
      auto n = arg(2) ? detail::parse_int_token(*arg(2)) : std::nullopt;
      if (!a || !n || !no_extra(2) || *n < 0 || *n > 64)
        return fail(AsmErrorKind::Syntax, line_no,
                    "usage: call <fn> <argc 0..64>");
      fixups.push_back(Fixup{chunk.code.size(), *a, true, line_no,
                             static_cast<std::int32_t>(*n)});
      emit(Op::Call, -1, static_cast<std::int32_t>(*n));
    } else if (op == "host") {
      auto a = arg(1);
      auto n = arg(2) ? detail::parse_int_token(*arg(2)) : std::nullopt;
      if (!a || !n || !no_extra(2) || !detail::is_ident(*a) || *n < 0 ||
          *n > 64)
        return fail(AsmErrorKind::Syntax, line_no,
                    "usage: host <name> <argc 0..64>");
      emit(Op::HostCall, add_const(Value(*a)),
           static_cast<std::int32_t>(*n));
    } else if (op == "array_new") {
      auto n = arg(1) ? detail::parse_int_token(*arg(1)) : std::nullopt;
      if (!n || !no_extra(1) || *n < 0 || *n > 4096)
        return fail(AsmErrorKind::Syntax, line_no,
                    "usage: array_new <count 0..4096>");
      emit(Op::ArrayNew, static_cast<std::int32_t>(*n));
    } else {
      return fail(AsmErrorKind::UnknownInstruction, line_no,
                  "unknown instruction '" + op + "'");
    }
  }
  if (current)
    return fail(AsmErrorKind::UnterminatedFunction, current_fn_line,
                "function '" + current->name + "' missing .end");

  // Resolve fixups: calls by function name, jumps by
  // function-scoped label (target is "<fn>\x1f<label>").
  for (const auto& fx : fixups) {
    if (!fx.is_call) {
      std::size_t sep = fx.target.find('\x1f');
      std::string fn = fx.target.substr(0, sep);
      std::string label = fx.target.substr(sep + 1);
      auto fit = all_labels.find(fn);
      auto lit = fit == all_labels.end() ? std::map<std::string,
          std::int32_t>::iterator{} : fit->second.find(label);
      if (fit == all_labels.end() || lit == fit->second.end())
        return fail(AsmErrorKind::UnknownLabel, fx.line,
                    "unknown label '" + label + "' in function '" + fn + "'");
      chunk.code[fx.instr_index].a = lit->second;
    } else {
      const Function* f = chunk.find_function(fx.target);
      if (!f)
        return fail(AsmErrorKind::UnknownFunction, fx.line,
                    "call to unknown function '" + fx.target + "'");
      if (f->arity != fx.argc)
        return fail(AsmErrorKind::ArityMismatch, fx.line,
                    "call '" + fx.target + "' with " +
                        std::to_string(fx.argc) + " args, arity is " +
                        std::to_string(f->arity));
      std::int32_t idx =
          static_cast<std::int32_t>(f - chunk.functions.data());
      chunk.code[fx.instr_index].a = idx;
    }
  }
  result.chunk = std::move(chunk);
  return result;
}

// ---------------------------------------------------------------- VM

enum class Permission { None, FileRead, FileWrite, Network };

inline const char* to_string(Permission p) {
  switch (p) {
    case Permission::None: return "none";
    case Permission::FileRead: return "file_read";
    case Permission::FileWrite: return "file_write";
    case Permission::Network: return "network";
  }
  return "?";
}

enum class TrapKind {
  None,
  BudgetExceeded,
  CallDepthExceeded,
  StackOverflow,
  StackUnderflow,
  TypeError,
  DivisionByZero,
  IntegerOverflow,
  IndexOutOfRange,
  UnknownFunction,
  UnknownHostFunction,
  HostArityMismatch,
  HostTypeMismatch,
  HostError,
  PermissionDenied,
  FellOffFunction,
  BadChunk,
};

inline const char* to_string(TrapKind k) {
  switch (k) {
    case TrapKind::None: return "None";
    case TrapKind::BudgetExceeded: return "BudgetExceeded";
    case TrapKind::CallDepthExceeded: return "CallDepthExceeded";
    case TrapKind::StackOverflow: return "StackOverflow";
    case TrapKind::StackUnderflow: return "StackUnderflow";
    case TrapKind::TypeError: return "TypeError";
    case TrapKind::DivisionByZero: return "DivisionByZero";
    case TrapKind::IntegerOverflow: return "IntegerOverflow";
    case TrapKind::IndexOutOfRange: return "IndexOutOfRange";
    case TrapKind::UnknownFunction: return "UnknownFunction";
    case TrapKind::UnknownHostFunction: return "UnknownHostFunction";
    case TrapKind::HostArityMismatch: return "HostArityMismatch";
    case TrapKind::HostTypeMismatch: return "HostTypeMismatch";
    case TrapKind::HostError: return "HostError";
    case TrapKind::PermissionDenied: return "PermissionDenied";
    case TrapKind::FellOffFunction: return "FellOffFunction";
    case TrapKind::BadChunk: return "BadChunk";
  }
  return "?";
}

struct Trap {
  TrapKind kind = TrapKind::None;
  std::string message;
  std::string function;
  std::int32_t pc = -1;
};

struct RunResult {
  std::optional<Value> value;
  Trap trap;
  std::uint64_t instructions_executed = 0;
  bool ok() const { return value.has_value(); }
};

struct HostFunction {
  std::string name;
  std::string group;  // e.g. "weather", "audio", "fs"; "" = core
  Permission permission = Permission::None;
  std::vector<ValueType> params;
  std::function<Value(const std::vector<Value>&)> fn;
};

enum class RegisterError { None, DuplicateHostFunction, BadName, NoCallable };

inline const char* to_string(RegisterError e) {
  switch (e) {
    case RegisterError::None: return "None";
    case RegisterError::DuplicateHostFunction: return "DuplicateHostFunction";
    case RegisterError::BadName: return "BadName";
    case RegisterError::NoCallable: return "NoCallable";
  }
  return "?";
}

struct VmLimits {
  std::uint64_t instruction_budget = 100000;  // per run() call (per tick)
  std::size_t max_call_depth = 64;
  std::size_t max_stack = 4096;
};

class Vm {
 public:
  explicit Vm(VmLimits limits = {}) : limits_(limits) {}

  RegisterError register_host(HostFunction host) {
    if (!detail::is_ident(host.name)) return RegisterError::BadName;
    if (!host.fn) return RegisterError::NoCallable;
    if (hosts_.count(host.name))
      return RegisterError::DuplicateHostFunction;
    hosts_.emplace(host.name, std::move(host));
    return RegisterError::None;
  }

  // Permission surface. Default: no permissions, no host groups
  // beyond core (""). A mod sandbox sets these from its manifest;
  // a trusted first-party script host may grant explicitly.
  void grant(Permission p) { granted_.insert(p); }
  void allow_group(const std::string& group) { groups_.insert(group); }
  bool has_permission(Permission p) const {
    return p == Permission::None || granted_.count(p) > 0;
  }
  bool group_allowed(const std::string& group) const {
    return group.empty() || groups_.count(group) > 0;
  }

  // Isolated global namespace of this VM instance.
  void set_global(const std::string& name, Value v) {
    globals_[name] = std::move(v);
  }
  std::optional<Value> get_global(const std::string& name) const {
    auto it = globals_.find(name);
    if (it == globals_.end()) return std::nullopt;
    return it->second;
  }

  RunResult run(const Chunk& chunk, const std::string& entry = "main",
                const std::vector<Value>& args = {}) {
    RunResult out;
    const Function* entry_fn = chunk.find_function(entry);
    if (!entry_fn) {
      out.trap = Trap{TrapKind::UnknownFunction,
                      "entry function '" + entry + "' not in chunk", entry,
                      -1};
      return out;
    }
    if (static_cast<std::int32_t>(args.size()) != entry_fn->arity) {
      out.trap = Trap{TrapKind::HostArityMismatch,
                      "entry '" + entry + "' arity " +
                          std::to_string(entry_fn->arity) + ", got " +
                          std::to_string(args.size()),
                      entry, -1};
      return out;
    }
    // Declared globals start as nil unless the host preset them.
    for (const auto& g : chunk.globals)
      if (!globals_.count(g)) globals_[g] = Value(Nil{});

    struct Frame {
      const Function* fn;
      std::int32_t pc;
      std::vector<Value> locals;
      std::size_t stack_base;  // operand stack size on entry
    };
    std::vector<Value> stack;
    std::vector<Frame> frames;
    auto push_frame = [&](const Function* f, std::vector<Value> argv) {
      Frame fr;
      fr.fn = f;
      fr.pc = f->entry;
      fr.locals.assign(static_cast<std::size_t>(f->locals), Value(Nil{}));
      for (std::size_t i = 0; i < argv.size() && i < fr.locals.size(); ++i)
        fr.locals[i] = std::move(argv[i]);
      fr.stack_base = stack.size();
      frames.push_back(std::move(fr));
    };
    push_frame(entry_fn, args);

    auto trap = [&](TrapKind kind, std::string msg) {
      out.trap = Trap{kind, std::move(msg),
                      frames.empty() ? entry : frames.back().fn->name,
                      frames.empty() ? -1 : frames.back().pc};
      return out;
    };

    std::uint64_t budget = limits_.instruction_budget;
    while (!frames.empty()) {
      Frame& fr = frames.back();
      // Function extent: [entry, next function entry or code end).
      std::int32_t fn_end = static_cast<std::int32_t>(chunk.code.size());
      for (const auto& f : chunk.functions)
        if (f.entry > fr.fn->entry) fn_end = std::min(fn_end, f.entry);
      if (fr.pc < fr.fn->entry || fr.pc >= fn_end)
        return trap(TrapKind::FellOffFunction,
                    "execution left function '" + fr.fn->name +
                        "' without ret");
      if (budget == 0)
        return trap(TrapKind::BudgetExceeded,
                    "instruction budget " +
                        std::to_string(limits_.instruction_budget) +
                        " exhausted in '" + fr.fn->name + "'");
      --budget;
      ++out.instructions_executed;
      Instr in = chunk.code[static_cast<std::size_t>(fr.pc)];
      ++fr.pc;

      auto need = [&](std::size_t n) -> bool {
        return stack.size() - fr.stack_base >= n;
      };
      auto push = [&](Value v) -> bool {
        if (stack.size() >= limits_.max_stack) return false;
        stack.push_back(std::move(v));
        return true;
      };
      auto pop = [&]() {
        Value v = std::move(stack.back());
        stack.pop_back();
        return v;
      };

      switch (in.op) {
        case Op::Const: {
          if (in.a < 0 ||
              in.a >= static_cast<std::int32_t>(chunk.constants.size()))
            return trap(TrapKind::BadChunk, "constant index out of range");
          if (!push(chunk.constants[static_cast<std::size_t>(in.a)]))
            return trap(TrapKind::StackOverflow, "operand stack limit");
          break;
        }
        case Op::Pop:
          if (!need(1)) return trap(TrapKind::StackUnderflow, "pop");
          stack.pop_back();
          break;
        case Op::Dup:
          if (!need(1)) return trap(TrapKind::StackUnderflow, "dup");
          if (!push(stack.back()))
            return trap(TrapKind::StackOverflow, "operand stack limit");
          break;
        case Op::LoadLocal:
          if (in.a < 0 || in.a >= fr.fn->locals)
            return trap(TrapKind::BadChunk, "local slot out of range");
          if (!push(fr.locals[static_cast<std::size_t>(in.a)]))
            return trap(TrapKind::StackOverflow, "operand stack limit");
          break;
        case Op::StoreLocal:
          if (!need(1)) return trap(TrapKind::StackUnderflow, "store_local");
          if (in.a < 0 || in.a >= fr.fn->locals)
            return trap(TrapKind::BadChunk, "local slot out of range");
          fr.locals[static_cast<std::size_t>(in.a)] = pop();
          break;
        case Op::LoadGlobal:
        case Op::StoreGlobal: {
          if (in.a < 0 ||
              in.a >= static_cast<std::int32_t>(chunk.globals.size()))
            return trap(TrapKind::BadChunk, "global index out of range");
          const std::string& name =
              chunk.globals[static_cast<std::size_t>(in.a)];
          if (in.op == Op::LoadGlobal) {
            auto it = globals_.find(name);
            if (!push(it == globals_.end() ? Value(Nil{}) : it->second))
              return trap(TrapKind::StackOverflow, "operand stack limit");
          } else {
            if (!need(1))
              return trap(TrapKind::StackUnderflow, "store_global");
            globals_[name] = pop();
          }
          break;
        }
        case Op::Add: case Op::Sub: case Op::Mul: case Op::Div:
        case Op::Mod: {
          if (!need(2)) return trap(TrapKind::StackUnderflow, "arithmetic");
          Value b = pop();
          Value a = pop();
          if (in.op == Op::Add && a.is_string() && b.is_string()) {
            if (!push(Value(a.as_string() + b.as_string())))
              return trap(TrapKind::StackOverflow, "operand stack limit");
            break;
          }
          if (!a.is_number() || !b.is_number())
            return trap(TrapKind::TypeError,
                        std::string("arithmetic on ") + a.type_name() +
                            " and " + b.type_name());
          if (a.is_int() && b.is_int()) {
            std::int64_t x = a.as_int(), y = b.as_int(), r = 0;
            bool overflow = false;
            switch (in.op) {
              case Op::Add: overflow = detail::add_overflow_i64(x, y, &r); break;
              case Op::Sub: overflow = detail::sub_overflow_i64(x, y, &r); break;
              case Op::Mul: overflow = detail::mul_overflow_i64(x, y, &r); break;
              case Op::Div:
                if (y == 0)
                  return trap(TrapKind::DivisionByZero, "integer division by zero");
                if (x == std::numeric_limits<std::int64_t>::min() && y == -1)
                  overflow = true;
                else
                  r = x / y;
                break;
              case Op::Mod:
                if (y == 0)
                  return trap(TrapKind::DivisionByZero, "integer modulo by zero");
                r = (x == std::numeric_limits<std::int64_t>::min() && y == -1)
                        ? 0
                        : x % y;
                break;
              default: break;
            }
            if (overflow)
              return trap(TrapKind::IntegerOverflow,
                          "int64 arithmetic overflow");
            if (!push(Value(r)))
              return trap(TrapKind::StackOverflow, "operand stack limit");
          } else {
            double x = a.as_double(), y = b.as_double(), r = 0;
            switch (in.op) {
              case Op::Add: r = x + y; break;
              case Op::Sub: r = x - y; break;
              case Op::Mul: r = x * y; break;
              case Op::Div:
                if (y == 0.0)
                  return trap(TrapKind::DivisionByZero, "division by zero");
                r = x / y;
                break;
              case Op::Mod:
                if (y == 0.0)
                  return trap(TrapKind::DivisionByZero, "modulo by zero");
                r = std::fmod(x, y);
                break;
              default: break;
            }
            if (!push(Value(r)))
              return trap(TrapKind::StackOverflow, "operand stack limit");
          }
          break;
        }
        case Op::Neg: {
          if (!need(1)) return trap(TrapKind::StackUnderflow, "neg");
          Value a = pop();
          if (a.is_int()) {
            if (a.as_int() == std::numeric_limits<std::int64_t>::min())
              return trap(TrapKind::IntegerOverflow, "neg of INT64_MIN");
            if (!push(Value(-a.as_int())))
              return trap(TrapKind::StackOverflow, "operand stack limit");
          } else if (a.is_double()) {
            if (!push(Value(-a.as_double())))
              return trap(TrapKind::StackOverflow, "operand stack limit");
          } else {
            return trap(TrapKind::TypeError,
                        std::string("neg on ") + a.type_name());
          }
          break;
        }
        case Op::Eq: case Op::Ne: case Op::Lt: case Op::Le:
        case Op::Gt: case Op::Ge: {
          if (!need(2)) return trap(TrapKind::StackUnderflow, "compare");
          Value b = pop();
          Value a = pop();
          bool r = false;
          if (in.op == Op::Eq || in.op == Op::Ne) {
            r = values_equal(a, b);
            if (in.op == Op::Ne) r = !r;
          } else if (a.is_number() && b.is_number()) {
            double x = a.as_double(), y = b.as_double();
            // exact int path when both int (double loses >2^53)
            if (a.is_int() && b.is_int()) {
              std::int64_t xi = a.as_int(), yi = b.as_int();
              r = in.op == Op::Lt ? xi < yi : in.op == Op::Le ? xi <= yi
                  : in.op == Op::Gt ? xi > yi : xi >= yi;
            } else {
              r = in.op == Op::Lt ? x < y : in.op == Op::Le ? x <= y
                  : in.op == Op::Gt ? x > y : x >= y;
            }
          } else if (a.is_string() && b.is_string()) {
            int c = a.as_string().compare(b.as_string());
            r = in.op == Op::Lt ? c < 0 : in.op == Op::Le ? c <= 0
                : in.op == Op::Gt ? c > 0 : c >= 0;
          } else {
            return trap(TrapKind::TypeError,
                        std::string("ordered compare on ") + a.type_name() +
                            " and " + b.type_name());
          }
          if (!push(Value(r)))
            return trap(TrapKind::StackOverflow, "operand stack limit");
          break;
        }
        case Op::And: case Op::Or: {
          if (!need(2)) return trap(TrapKind::StackUnderflow, "logic");
          Value b = pop();
          Value a = pop();
          bool r = in.op == Op::And ? (a.truthy() && b.truthy())
                                    : (a.truthy() || b.truthy());
          if (!push(Value(r)))
            return trap(TrapKind::StackOverflow, "operand stack limit");
          break;
        }
        case Op::Not: {
          if (!need(1)) return trap(TrapKind::StackUnderflow, "not");
          Value a = pop();
          if (!push(Value(!a.truthy())))
            return trap(TrapKind::StackOverflow, "operand stack limit");
          break;
        }
        case Op::Jump:
          fr.pc = in.a;
          break;
        case Op::JumpIfFalse:
        case Op::JumpIfTrue: {
          if (!need(1)) return trap(TrapKind::StackUnderflow, "jump_if");
          Value a = pop();
          bool take = in.op == Op::JumpIfTrue ? a.truthy() : !a.truthy();
          if (take) fr.pc = in.a;
          break;
        }
        case Op::Call: {
          if (in.a < 0 ||
              in.a >= static_cast<std::int32_t>(chunk.functions.size()))
            return trap(TrapKind::BadChunk, "call target out of range");
          const Function& callee =
              chunk.functions[static_cast<std::size_t>(in.a)];
          if (in.b != callee.arity)
            return trap(TrapKind::BadChunk,
                        "call argc does not match arity of '" + callee.name +
                            "'");
          if (!need(static_cast<std::size_t>(in.b)))
            return trap(TrapKind::StackUnderflow, "call arguments");
          if (frames.size() >= limits_.max_call_depth)
            return trap(TrapKind::CallDepthExceeded,
                        "call depth limit " +
                            std::to_string(limits_.max_call_depth) +
                            " at '" + callee.name + "'");
          std::vector<Value> argv(static_cast<std::size_t>(in.b));
          for (std::int32_t i = in.b - 1; i >= 0; --i)
            argv[static_cast<std::size_t>(i)] = pop();
          push_frame(&callee, std::move(argv));
          break;
        }
        case Op::HostCall: {
          if (in.a < 0 ||
              in.a >= static_cast<std::int32_t>(chunk.constants.size()) ||
              !chunk.constants[static_cast<std::size_t>(in.a)].is_string())
            return trap(TrapKind::BadChunk, "host name constant invalid");
          const std::string& name =
              chunk.constants[static_cast<std::size_t>(in.a)].as_string();
          auto hit = hosts_.find(name);
          if (hit == hosts_.end())
            return trap(TrapKind::UnknownHostFunction,
                        "host function '" + name + "' not registered");
          const HostFunction& host = hit->second;
          if (!group_allowed(host.group) || !has_permission(host.permission))
            return trap(TrapKind::PermissionDenied,
                        "host function '" + name + "' (group '" +
                            (host.group.empty() ? std::string("core")
                                                : host.group) +
                            "', permission " + to_string(host.permission) +
                            ") not granted to this script");
          if (in.b != static_cast<std::int32_t>(host.params.size()))
            return trap(TrapKind::HostArityMismatch,
                        "host '" + name + "' expects " +
                            std::to_string(host.params.size()) + " args, got " +
                            std::to_string(in.b));
          if (!need(static_cast<std::size_t>(in.b)))
            return trap(TrapKind::StackUnderflow, "host arguments");
          std::vector<Value> argv(static_cast<std::size_t>(in.b));
          for (std::int32_t i = in.b - 1; i >= 0; --i)
            argv[static_cast<std::size_t>(i)] = pop();
          for (std::size_t i = 0; i < argv.size(); ++i)
            if (!type_matches(host.params[i], argv[i]))
              return trap(TrapKind::HostTypeMismatch,
                          "host '" + name + "' arg " + std::to_string(i) +
                              " expects " + to_string(host.params[i]) +
                              ", got " + argv[i].type_name());
          Value ret;
          try {
            ret = host.fn(argv);
          } catch (const std::exception& e) {
            return trap(TrapKind::HostError,
                        "host '" + name + "' threw: " + e.what());
          } catch (...) {
            return trap(TrapKind::HostError,
                        "host '" + name + "' threw unknown exception");
          }
          if (!push(std::move(ret)))
            return trap(TrapKind::StackOverflow, "operand stack limit");
          break;
        }
        case Op::Ret: {
          Value ret = need(1) ? pop() : Value(Nil{});
          // Discard any extra operands this frame left behind.
          stack.resize(fr.stack_base);
          frames.pop_back();
          if (frames.empty()) {
            out.value = std::move(ret);
            return out;
          }
          if (!push(std::move(ret)))
            return trap(TrapKind::StackOverflow, "operand stack limit");
          break;
        }
        case Op::ArrayNew: {
          if (in.a < 0 || !need(static_cast<std::size_t>(in.a)))
            return trap(TrapKind::StackUnderflow, "array_new elements");
          std::vector<Value> items(static_cast<std::size_t>(in.a));
          for (std::int32_t i = in.a - 1; i >= 0; --i)
            items[static_cast<std::size_t>(i)] = pop();
          if (!push(Value::array(std::move(items))))
            return trap(TrapKind::StackOverflow, "operand stack limit");
          break;
        }
        case Op::ArrayGet: {
          if (!need(2)) return trap(TrapKind::StackUnderflow, "array_get");
          Value idx = pop();
          Value arr = pop();
          if (!arr.is_array() || !idx.is_int())
            return trap(TrapKind::TypeError,
                        std::string("array_get on ") + arr.type_name() +
                            " with " + idx.type_name() + " index");
          const auto& items = *arr.as_array();
          if (idx.as_int() < 0 ||
              idx.as_int() >= static_cast<std::int64_t>(items.size()))
            return trap(TrapKind::IndexOutOfRange,
                        "array index " + std::to_string(idx.as_int()) +
                            " outside [0," + std::to_string(items.size()) +
                            ")");
          if (!push(items[static_cast<std::size_t>(idx.as_int())]))
            return trap(TrapKind::StackOverflow, "operand stack limit");
          break;
        }
        case Op::ArraySet: {
          if (!need(3)) return trap(TrapKind::StackUnderflow, "array_set");
          Value val = pop();
          Value idx = pop();
          Value arr = pop();
          if (!arr.is_array() || !idx.is_int())
            return trap(TrapKind::TypeError,
                        std::string("array_set on ") + arr.type_name() +
                            " with " + idx.type_name() + " index");
          auto& items = *arr.as_array();
          if (idx.as_int() < 0 ||
              idx.as_int() > static_cast<std::int64_t>(items.size()))
            return trap(TrapKind::IndexOutOfRange,
                        "array_set index " + std::to_string(idx.as_int()) +
                            " outside [0," + std::to_string(items.size()) +
                            "] (append at size allowed)");
          if (idx.as_int() == static_cast<std::int64_t>(items.size()))
            items.push_back(std::move(val));
          else
            items[static_cast<std::size_t>(idx.as_int())] = std::move(val);
          if (!push(std::move(arr)))
            return trap(TrapKind::StackOverflow, "operand stack limit");
          break;
        }
        case Op::ArrayLen: {
          if (!need(1)) return trap(TrapKind::StackUnderflow, "array_len");
          Value a = pop();
          std::int64_t n;
          if (a.is_array())
            n = static_cast<std::int64_t>(a.as_array()->size());
          else if (a.is_string())
            n = static_cast<std::int64_t>(a.as_string().size());
          else if (a.is_table())
            n = static_cast<std::int64_t>(a.as_table()->size());
          else
            return trap(TrapKind::TypeError,
                        std::string("array_len on ") + a.type_name());
          if (!push(Value(n)))
            return trap(TrapKind::StackOverflow, "operand stack limit");
          break;
        }
        case Op::TableNew:
          if (!push(Value::table()))
            return trap(TrapKind::StackOverflow, "operand stack limit");
          break;
        case Op::TableGet: {
          if (!need(2)) return trap(TrapKind::StackUnderflow, "table_get");
          Value key = pop();
          Value tbl = pop();
          if (!tbl.is_table() || !key.is_string())
            return trap(TrapKind::TypeError,
                        std::string("table_get on ") + tbl.type_name() +
                            " with " + key.type_name() + " key");
          auto it = tbl.as_table()->find(key.as_string());
          if (!push(it == tbl.as_table()->end() ? Value(Nil{}) : it->second))
            return trap(TrapKind::StackOverflow, "operand stack limit");
          break;
        }
        case Op::TableSet: {
          if (!need(3)) return trap(TrapKind::StackUnderflow, "table_set");
          Value val = pop();
          Value key = pop();
          Value tbl = pop();
          if (!tbl.is_table() || !key.is_string())
            return trap(TrapKind::TypeError,
                        std::string("table_set on ") + tbl.type_name() +
                            " with " + key.type_name() + " key");
          if (val.is_nil())
            tbl.as_table()->erase(key.as_string());
          else
            (*tbl.as_table())[key.as_string()] = std::move(val);
          if (!push(std::move(tbl)))
            return trap(TrapKind::StackOverflow, "operand stack limit");
          break;
        }
      }
    }
    return trap(TrapKind::FellOffFunction, "no frames");  // unreachable
  }

 private:
  VmLimits limits_;
  std::map<std::string, HostFunction> hosts_;
  std::set<Permission> granted_;
  std::set<std::string> groups_;
  std::map<std::string, Value> globals_;
};

// ---------------------------------------------------------------- mods
//
// Manifest text format, one key = value per line ('#' comments):
//   id = my_mod
//   version = 1.2.0
//   engine_min = 0.6.0          (inclusive, optional)
//   engine_max = 1.0.0          (exclusive, optional)
//   depends = other_mod >=1.0.0 <2.0.0    (repeatable; bounds optional)
//   permissions = file_read, network      (file_read|file_write|network)
//   host_groups = weather, audio
// Unknown keys, bad versions and bad permission names are named
// errors with line numbers -- a manifest is never half-accepted.

struct SemVer {
  std::uint32_t major = 0, minor = 0, patch = 0;
  bool operator==(const SemVer& o) const {
    return major == o.major && minor == o.minor && patch == o.patch;
  }
  bool operator<(const SemVer& o) const {
    if (major != o.major) return major < o.major;
    if (minor != o.minor) return minor < o.minor;
    return patch < o.patch;
  }
  bool operator>=(const SemVer& o) const { return !(*this < o); }
};

inline std::string to_string(const SemVer& v) {
  return std::to_string(v.major) + "." + std::to_string(v.minor) + "." +
         std::to_string(v.patch);
}

inline std::optional<SemVer> parse_semver(const std::string& s) {
  std::vector<std::string> parts;
  std::size_t start = 0;
  while (true) {
    std::size_t dot = s.find('.', start);
    parts.push_back(s.substr(start, dot == std::string::npos
                                        ? std::string::npos
                                        : dot - start));
    if (dot == std::string::npos) break;
    start = dot + 1;
  }
  if (parts.empty() || parts.size() > 3) return std::nullopt;
  SemVer v;
  std::uint32_t* fields[3] = {&v.major, &v.minor, &v.patch};
  for (std::size_t i = 0; i < parts.size(); ++i) {
    if (parts[i].empty() || parts[i].size() > 9) return std::nullopt;
    for (char c : parts[i])
      if (!std::isdigit(static_cast<unsigned char>(c))) return std::nullopt;
    *fields[i] = static_cast<std::uint32_t>(std::stoul(parts[i]));
  }
  return v;
}

struct ModDependency {
  std::string id;
  std::optional<SemVer> min_version;        // inclusive
  std::optional<SemVer> max_version_excl;   // exclusive
};

struct ModManifest {
  std::string id;
  SemVer version;
  std::optional<SemVer> engine_min;
  std::optional<SemVer> engine_max_excl;
  std::vector<ModDependency> dependencies;
  std::set<Permission> permissions;
  std::set<std::string> host_groups;
};

enum class ManifestErrorKind {
  None,
  Syntax,
  UnknownKey,
  MissingId,
  MissingVersion,
  BadId,
  BadVersion,
  BadPermission,
  DuplicateKey,
};

inline const char* to_string(ManifestErrorKind k) {
  switch (k) {
    case ManifestErrorKind::None: return "None";
    case ManifestErrorKind::Syntax: return "Syntax";
    case ManifestErrorKind::UnknownKey: return "UnknownKey";
    case ManifestErrorKind::MissingId: return "MissingId";
    case ManifestErrorKind::MissingVersion: return "MissingVersion";
    case ManifestErrorKind::BadId: return "BadId";
    case ManifestErrorKind::BadVersion: return "BadVersion";
    case ManifestErrorKind::BadPermission: return "BadPermission";
    case ManifestErrorKind::DuplicateKey: return "DuplicateKey";
  }
  return "?";
}

struct ManifestResult {
  std::optional<ModManifest> manifest;
  ManifestErrorKind error = ManifestErrorKind::None;
  int line = 0;
  std::string message;
  bool ok() const { return manifest.has_value(); }
};

inline ManifestResult parse_manifest(const std::string& text) {
  ManifestResult out;
  ModManifest m;
  bool have_id = false, have_version = false;
  std::set<std::string> seen_single;
  auto fail = [&](ManifestErrorKind k, int line, std::string msg) {
    out.error = k;
    out.line = line;
    out.message = std::move(msg);
    return out;
  };
  std::istringstream in(text);
  std::string raw;
  int line_no = 0;
  while (std::getline(in, raw)) {
    ++line_no;
    std::string line = detail::trim(raw.substr(0, raw.find('#')));
    if (line.empty()) continue;
    std::size_t eq = line.find('=');
    if (eq == std::string::npos)
      return fail(ManifestErrorKind::Syntax, line_no,
                  "expected key = value: '" + line + "'");
    std::string key = detail::trim(line.substr(0, eq));
    std::string value = detail::trim(line.substr(eq + 1));
    if (value.empty())
      return fail(ManifestErrorKind::Syntax, line_no,
                  "empty value for '" + key + "'");
    if (key != "depends") {
      if (seen_single.count(key))
        return fail(ManifestErrorKind::DuplicateKey, line_no,
                    "duplicate key '" + key + "'");
      seen_single.insert(key);
    }
    if (key == "id") {
      if (!detail::is_ident(value) || value.find('.') != std::string::npos)
        return fail(ManifestErrorKind::BadId, line_no,
                    "bad mod id '" + value + "'");
      m.id = value;
      have_id = true;
    } else if (key == "version" || key == "engine_min" ||
               key == "engine_max") {
      auto v = parse_semver(value);
      if (!v)
        return fail(ManifestErrorKind::BadVersion, line_no,
                    "bad version '" + value + "' for " + key);
      if (key == "version") {
        m.version = *v;
        have_version = true;
      } else if (key == "engine_min") {
        m.engine_min = *v;
      } else {
        m.engine_max_excl = *v;
      }
    } else if (key == "depends") {
      std::istringstream ds(value);
      ModDependency dep;
      if (!(ds >> dep.id) || !detail::is_ident(dep.id))
        return fail(ManifestErrorKind::Syntax, line_no,
                    "usage: depends = <id> [>=x.y.z] [<x.y.z]");
      std::string bound;
      while (ds >> bound) {
        if (bound.rfind(">=", 0) == 0) {
          auto v = parse_semver(bound.substr(2));
          if (!v)
            return fail(ManifestErrorKind::BadVersion, line_no,
                        "bad bound '" + bound + "'");
          dep.min_version = *v;
        } else if (bound.rfind("<", 0) == 0) {
          auto v = parse_semver(bound.substr(1));
          if (!v)
            return fail(ManifestErrorKind::BadVersion, line_no,
                        "bad bound '" + bound + "'");
          dep.max_version_excl = *v;
        } else {
          return fail(ManifestErrorKind::Syntax, line_no,
                      "bad dependency bound '" + bound +
                          "' (only >=min and <max)");
        }
      }
      m.dependencies.push_back(std::move(dep));
    } else if (key == "permissions") {
      std::istringstream ps(value);
      std::string item;
      while (std::getline(ps, item, ',')) {
        item = detail::trim(item);
        if (item == "file_read") m.permissions.insert(Permission::FileRead);
        else if (item == "file_write") m.permissions.insert(Permission::FileWrite);
        else if (item == "network") m.permissions.insert(Permission::Network);
        else
          return fail(ManifestErrorKind::BadPermission, line_no,
                      "unknown permission '" + item +
                          "' (file_read|file_write|network)");
      }
    } else if (key == "host_groups") {
      std::istringstream gs(value);
      std::string item;
      while (std::getline(gs, item, ',')) {
        item = detail::trim(item);
        if (!detail::is_ident(item))
          return fail(ManifestErrorKind::Syntax, line_no,
                      "bad host group '" + item + "'");
        m.host_groups.insert(item);
      }
    } else {
      return fail(ManifestErrorKind::UnknownKey, line_no,
                  "unknown manifest key '" + key + "'");
    }
  }
  if (!have_id)
    return fail(ManifestErrorKind::MissingId, 0, "manifest has no id");
  if (!have_version)
    return fail(ManifestErrorKind::MissingVersion, 0,
                "manifest '" + m.id + "' has no version");
  out.manifest = std::move(m);
  return out;
}

enum class ResolveErrorKind {
  None,
  DuplicateMod,
  MissingDependency,
  DependencyVersionMismatch,
  EngineVersionMismatch,
  DependencyCycle,
};

inline const char* to_string(ResolveErrorKind k) {
  switch (k) {
    case ResolveErrorKind::None: return "None";
    case ResolveErrorKind::DuplicateMod: return "DuplicateMod";
    case ResolveErrorKind::MissingDependency: return "MissingDependency";
    case ResolveErrorKind::DependencyVersionMismatch:
      return "DependencyVersionMismatch";
    case ResolveErrorKind::EngineVersionMismatch:
      return "EngineVersionMismatch";
    case ResolveErrorKind::DependencyCycle: return "DependencyCycle";
  }
  return "?";
}

struct ResolveResult {
  std::vector<std::string> load_order;  // dependencies first
  ResolveErrorKind error = ResolveErrorKind::None;
  std::string message;
  bool ok() const { return error == ResolveErrorKind::None; }
};

inline ResolveResult resolve_mods(const std::vector<ModManifest>& mods,
                                  SemVer engine_version) {
  ResolveResult out;
  std::map<std::string, const ModManifest*> by_id;
  for (const auto& m : mods) {
    if (by_id.count(m.id)) {
      out.error = ResolveErrorKind::DuplicateMod;
      out.message = "duplicate mod id '" + m.id + "'";
      return out;
    }
    by_id[m.id] = &m;
  }
  for (const auto& m : mods) {
    if (m.engine_min && engine_version < *m.engine_min) {
      out.error = ResolveErrorKind::EngineVersionMismatch;
      out.message = "mod '" + m.id + "' needs engine >= " +
                    to_string(*m.engine_min) + ", engine is " +
                    to_string(engine_version);
      return out;
    }
    if (m.engine_max_excl && !(engine_version < *m.engine_max_excl)) {
      out.error = ResolveErrorKind::EngineVersionMismatch;
      out.message = "mod '" + m.id + "' needs engine < " +
                    to_string(*m.engine_max_excl) + ", engine is " +
                    to_string(engine_version);
      return out;
    }
    for (const auto& dep : m.dependencies) {
      auto it = by_id.find(dep.id);
      if (it == by_id.end()) {
        out.error = ResolveErrorKind::MissingDependency;
        out.message =
            "mod '" + m.id + "' depends on missing '" + dep.id + "'";
        return out;
      }
      SemVer have = it->second->version;
      if ((dep.min_version && have < *dep.min_version) ||
          (dep.max_version_excl && !(have < *dep.max_version_excl))) {
        out.error = ResolveErrorKind::DependencyVersionMismatch;
        out.message = "mod '" + m.id + "' needs '" + dep.id + "' " +
                      (dep.min_version
                           ? ">=" + to_string(*dep.min_version) + " "
                           : "") +
                      (dep.max_version_excl
                           ? "<" + to_string(*dep.max_version_excl)
                           : "") +
                      ", have " + to_string(have);
        return out;
      }
    }
  }
  // DFS topo sort with cycle path reporting. Iteration over the
  // input order keeps the result deterministic for a given input.
  std::map<std::string, int> state;  // 0 unvisited 1 in-stack 2 done
  std::vector<std::string> stack_path;
  std::function<bool(const std::string&)> visit =
      [&](const std::string& id) -> bool {
    state[id] = 1;
    stack_path.push_back(id);
    for (const auto& dep : by_id[id]->dependencies) {
      if (state[dep.id] == 1) {
        std::string path;
        bool in_cycle = false;
        for (const auto& p : stack_path) {
          if (p == dep.id) in_cycle = true;
          if (in_cycle) path += (path.empty() ? "" : " -> ") + p;
        }
        out.error = ResolveErrorKind::DependencyCycle;
        out.message = "dependency cycle: " + path + " -> " + dep.id;
        return false;
      }
      if (state[dep.id] == 0 && !visit(dep.id)) return false;
    }
    stack_path.pop_back();
    state[id] = 2;
    out.load_order.push_back(id);
    return true;
  };
  for (const auto& m : mods)
    if (state[m.id] == 0 && !visit(m.id)) {
      out.load_order.clear();
      return out;
    }
  return out;
}

// One loaded mod: manifest + its own VM. The host registers the
// full host API surface into the VM; the manifest's permissions
// and groups decide what this mod may actually call. Globals are
// per-instance, so two mods using the same global name never see
// each other's values through this layer.
struct ModInstance {
  ModManifest manifest;
  Chunk chunk;
  Vm vm;

  ModInstance(ModManifest m, Chunk c, VmLimits limits = {})
      : manifest(std::move(m)), chunk(std::move(c)), vm(limits) {
    for (Permission p : manifest.permissions) vm.grant(p);
    for (const auto& g : manifest.host_groups) vm.allow_group(g);
  }
};

}  // namespace wf::script
