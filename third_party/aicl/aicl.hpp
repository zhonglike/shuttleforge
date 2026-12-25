// AICL — AI-Native Universal Computing Language
// Core header: values, errors, lexer/parser/AST, bytecode IR, VM, runtime.
// .aijs and .aicl are the exact same source format (SPEC §2, highest priority).
#pragma once
#include <cstdint>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include <optional>
#include <stdexcept>
#include <algorithm>
#include <atomic>  // WF-A1 patch: host cancel flag (see README.md)

namespace aicl {

inline const char* VERSION = "0.2.8";

// ---------- bilingual errors ----------
struct Error : std::exception {
  std::string code;      // e.g. E_PARSE
  std::string zh, en;
  int line = 0, col = 0;
  std::string file;
  bool isThrowValue = false;  // user THROW payload in `payload`
  std::string payload;
  Error(std::string c, std::string z, std::string e, int ln = 0)
      : code(std::move(c)), zh(std::move(z)), en(std::move(e)), line(ln) {}
  const char* what() const noexcept override { return en.c_str(); }
  std::string render(const std::string& lang) const;
};
[[noreturn]] inline void fail(const std::string& code, const std::string& zh,
                              const std::string& en, int line = 0) {
  throw Error(code, zh, en, line);
}

// ---------- values ----------
struct Value;
struct FunctionObj;
struct Chunk;
using ArrayPtr = std::shared_ptr<std::vector<Value>>;
using ObjectPtr = std::shared_ptr<std::vector<std::pair<std::string, Value>>>;

struct GlobalCell {
  Value* v = nullptr;  // owned via map below (placeholder, see Globals)
};
struct Globals {
  std::map<std::string, Value> vars;
  std::map<std::string, int> typeTag;   // 0 none 1 INT 2 FLOAT 3 TEXT 4 BOOL
  std::map<std::string, bool> isConst;
  std::vector<std::string> exports;     // EXPORT names in declaration order
  std::string dir;                      // directory of defining source (imports)
};
using GlobalsPtr = std::shared_ptr<Globals>;

struct BuiltinFn {
  std::string name;
  std::function<Value(const std::vector<Value>&, int line)> fn;
};

struct FunctionObj {
  std::string name;
  std::vector<std::string> params;
  std::shared_ptr<Chunk> chunk;
  GlobalsPtr globals;  // defining module scope (no local capture; see SYNTAX.md)
};

struct Value {
  enum Type { Null, Bool, Int, Float, Text, Array, Object, Function, Builtin } type = Null;
  bool b = false;
  int64_t i = 0;
  double f = 0;
  std::string s;
  ArrayPtr arr;
  ObjectPtr obj;
  std::shared_ptr<FunctionObj> fn;
  std::shared_ptr<BuiltinFn> builtin;

  static Value null() { return Value(); }
  static Value boolean(bool v) { Value x; x.type = Bool; x.b = v; return x; }
  static Value integer(int64_t v) { Value x; x.type = Int; x.i = v; return x; }
  static Value real(double v) { Value x; x.type = Float; x.f = v; return x; }
  static Value text(std::string v) { Value x; x.type = Text; x.s = std::move(v); return x; }
  static Value array(ArrayPtr v) { Value x; x.type = Array; x.arr = std::move(v); return x; }
  static Value object(ObjectPtr v) { Value x; x.type = Object; x.obj = std::move(v); return x; }
  static Value function(std::shared_ptr<FunctionObj> v) { Value x; x.type = Function; x.fn = std::move(v); return x; }
  static Value builtinFn(std::shared_ptr<BuiltinFn> v) { Value x; x.type = Builtin; x.builtin = std::move(v); return x; }

  bool isNumber() const { return type == Int || type == Float; }
  double asDouble() const { return type == Int ? (double)i : f; }
  bool truthy() const {
    switch (type) {
      case Null: return false;
      case Bool: return b;
      case Int: return i != 0;
      case Float: return f != 0.0;
      case Text: return !s.empty();
      default: return true;
    }
  }
  std::string typeName() const {
    switch (type) {
      case Null: return "NULL"; case Bool: return "BOOL"; case Int: return "INT";
      case Float: return "FLOAT"; case Text: return "TEXT"; case Array: return "ARRAY";
      case Object: return "OBJECT"; case Function: case Builtin: return "FUNCTION";
    }
    return "?";
  }
  std::string display() const;   // human form (PRINT)
  std::string repr() const;      // quoted form (containers / JSON-ish)
};

inline Value* objFind(const ObjectPtr& o, const std::string& k) {
  for (auto& kv : *o) if (kv.first == k) return &kv.second;
  return nullptr;
}
inline void objSet(const ObjectPtr& o, const std::string& k, Value v) {
  if (auto* p = objFind(o, k)) { *p = std::move(v); return; }
  o->push_back({k, std::move(v)});
}

// ---------- lexer ----------
enum class Tok {
  End, Newline, Ident, IntLit, FloatLit, TextLit,
  Print, Let, Const, IntKw, FloatKw, TextKw, BoolKw,
  If, Else, While, For, From, To, Step, In, Break, Continue,
  Function, Return, Module, Import, Export, As, Try, Catch, Throw,
  True, False, NullKw, And, Or, Not, Operator, Parallel,
  Network, Ai,  // Ai: text holds ASK/THINK/... ; Network handled by parser words
  Plus, Minus, Star, Slash, Percent, Caret,
  Eq, EqEq, NotEq, Lt, Gt, LtEq, GtEq, PlusEq, MinusEq, StarEq, SlashEq,
  LParen, RParen, LBrace, RBrace, LBracket, RBracket,
  Comma, Semi, Colon, Dot, Question, CustomOp
};
struct Token {
  Tok kind;
  std::string text;   // ident / string value / operator / AI kind
  int64_t i = 0;
  double f = 0;
  int line = 1, col = 1;
};
std::vector<Token> lex(const std::string& source, const std::string& file);
std::string preprocessNatural(const std::string& source);  // 计算… / = … lines

// ---------- AST ----------
struct Node {
  std::string kind;            // see parser.cpp
  std::string text;            // name / operator / literal text
  int64_t i = 0;
  double f = 0;
  int line = 0;
  std::vector<std::shared_ptr<Node>> kids;
  std::vector<std::string> names;  // params / object keys / exports
};
using NodePtr = std::shared_ptr<Node>;
NodePtr parse(const std::vector<Token>& toks, const std::string& file);

// Semantic analysis: returns diagnostics (empty = clean). Throws only on
// hard structural errors already caught by parser; semantic issues are
// reported as Error values in the list.
std::vector<Error> semanticCheck(const NodePtr& root, const std::string& file);

// ---------- bytecode IR ----------
enum Op : uint8_t {
  OP_CONST, OP_NULL, OP_TRUE, OP_FALSE, OP_POP, OP_DUP,
  OP_LOAD_LOCAL, OP_STORE_LOCAL, OP_LOAD_GLOBAL, OP_STORE_GLOBAL, OP_DEFINE_GLOBAL,
  OP_CALL, OP_CALL_METHOD, OP_RETURN, OP_JUMP, OP_JUMP_IF_FALSE, OP_JUMP_IF_TRUE,
  OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD, OP_POW, OP_NEG, OP_NOT,
  OP_EQ, OP_NE, OP_LT, OP_LE, OP_GT, OP_GE,
  OP_BUILD_ARRAY, OP_BUILD_OBJECT, OP_INDEX, OP_STORE_INDEX, OP_MEMBER, OP_STORE_MEMBER,
  OP_PRINT, OP_THROW, OP_PUSH_HANDLER, OP_POP_HANDLER,
  OP_MAKE_FUNCTION, OP_IMPORT, OP_MODULE, OP_AI, OP_NETWORK, OP_CHECK_TYPE,
  OP_INC_LOCAL, OP_INC_GLOBAL
};
struct Instr { uint8_t op; int32_t arg = 0; int32_t arg2 = 0; int line = 0; };
struct Chunk {
  std::string name;
  std::vector<Instr> code;
  std::vector<Value> constants;                    // scalars / text / function templates
  std::vector<std::shared_ptr<Chunk>> functions;   // nested function chunks
  std::vector<std::string> exports;
  std::vector<std::string> params;
  int localCount = 0;
};
std::shared_ptr<Chunk> compile(const NodePtr& root, const std::string& name);

// .aicb serialization — contains NO source filename, so identical .aijs/.aicl
// content compiles to byte-identical bytecode (equivalence regression).
std::string serializeChunk(const Chunk& c);
std::shared_ptr<Chunk> deserializeChunk(const std::string& bytes);

// ---------- runtime ----------
struct Runtime {
  std::string lang = "zh";            // zh | en
  std::string intensity = "HIGH";     // default HIGH (SPEC §3.3)
  std::string backend;                // empty = from config
  bool networkOn = false;             // default offline (SPEC §3.5)
  std::string apiBase;                // AIAPI(...) runtime override (memory only)
  std::string apiKey;                 // AIAPI(...) key, memory only, never saved
  std::string model;                  // AIAPI(...) optional model override
  std::vector<std::string> args;      // program args after --
  std::map<std::string, GlobalsPtr> moduleCache;
  int depth = 0;
  // WF-A1 host-embedding patches (Shuttleforge, 2026-12-25; upstream
  // 0.2.8 has neither): cancelFlag lets the host terminate a runaway
  // script (VM checks it periodically, E_TIMEOUT is uncatchable);
  // fileRoot, when non-empty, confines IMPORT to that directory tree.
  std::atomic<bool>* cancelFlag = nullptr;
  std::string fileRoot;
};
extern thread_local Runtime* g_rt;

GlobalsPtr makeGlobals(const std::string& dir);
Value runChunk(const std::shared_ptr<Chunk>& chunk, GlobalsPtr globals,
               const std::vector<Value>& args = {});
Value callValue(const Value& callee, const std::vector<Value>& args, int line);
void installStdlib(GlobalsPtr g);

// ---------- AI / network / token economy (ai.cpp) ----------
struct AiConfig {
  std::string backend = "API";        // API | LOCAL_O | LOCAL_L
  std::string apiBase = "https://api.openai.com/v1";
  std::string model = "gpt-4o-mini";
  std::string apiKeyEnv = "AICL_API_KEY";
  std::string localOBase = "http://127.0.0.1:11434";
  std::string localOModel = "llama3.1";
  std::string localOProtocol = "ollama";  // ollama | openai
  std::string localLBase;             // http://127.0.0.1:8080 (OpenAI-compatible)
  std::string localLModel = "local";
  std::string localLCommand;          // stdin prompt -> stdout answer
  std::string intensity = "HIGH";
  std::string searchUrl;              // template with {q}
  double priceInPer1k = 0.0, priceOutPer1k = 0.0;
};
AiConfig loadConfig();
std::string configPath();
void saveConfigValue(const std::string& key, const std::string& value);
std::string aiclHome();               // ~/.aicl or $AICL_HOME
Value aiInstruction(const std::string& kind, const std::string& prompt,
                    const std::string& intensity, const std::string& backend, int line);
Value networkOp(const std::string& op, const std::vector<Value>& args, int line);
std::string statsReport();
int estimateTokens(const std::string& text);

// ---------- small utilities (util.cpp) ----------
std::string readFileBytes(const std::string& path, bool& ok);
bool writeFileBytes(const std::string& path, const std::string& data);
std::string dirOf(const std::string& path);
std::string baseOf(const std::string& path);
std::string extOf(const std::string& path);   // lower-case, with dot
std::string joinPath(const std::string& a, const std::string& b);
bool fileExists(const std::string& path);
std::string jsonEscape(const std::string& s);
Value jsonParse(const std::string& text, int line = 0);
std::string jsonStringify(const Value& v);
std::string trim(const std::string& s);
std::string lowerAscii(std::string s);
std::string sha256Hex(const std::string& data);

}  // namespace aicl
