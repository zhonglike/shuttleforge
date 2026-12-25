#include "aicl.hpp"
#include <cstdio>
#include <filesystem>
#include <mutex>

namespace aicl {

thread_local Runtime* g_rt = nullptr;
static std::mutex g_globalsMutex;
static thread_local std::optional<Value> g_throwValue;

GlobalsPtr makeGlobals(const std::string& dir) {
  auto g = std::make_shared<Globals>();
  g->dir = dir;
  installStdlib(g);
  return g;
}

static std::string numErr(const Value& a, const Value& b) {
  return a.typeName() + " / " + b.typeName();
}
static Value arith(uint8_t op, const Value& a, const Value& b, int line) {
  if (op == OP_ADD && (a.type == Value::Text || b.type == Value::Text))
    return Value::text(a.display() + b.display());
  if (op == OP_ADD && a.type == Value::Array && b.type == Value::Array) {
    auto r = std::make_shared<std::vector<Value>>(*a.arr);
    r->insert(r->end(), b.arr->begin(), b.arr->end());
    return Value::array(r);
  }
  if (op == OP_MUL && a.type == Value::Text && b.type == Value::Int) {
    std::string r;
    for (int64_t i = 0; i < b.i && i < 1000000; i++) r += a.s;
    return Value::text(r);
  }
  if (!a.isNumber() || !b.isNumber())
    fail("E_TYPE", "算术运算需要数字，得到 " + numErr(a, b),
         "arithmetic needs numbers, got " + numErr(a, b), line);
  if (a.type == Value::Int && b.type == Value::Int && op != OP_DIV && op != OP_POW) {
    switch (op) {
      case OP_ADD: return Value::integer(a.i + b.i);
      case OP_SUB: return Value::integer(a.i - b.i);
      case OP_MUL: return Value::integer(a.i * b.i);
      case OP_MOD:
        if (b.i == 0) fail("E_MATH", "不能对零取模", "modulo by zero", line);
        return Value::integer(a.i % b.i);
    }
  }
  double x = a.asDouble(), y = b.asDouble();
  switch (op) {
    case OP_ADD: return Value::real(x + y);
    case OP_SUB: return Value::real(x - y);
    case OP_MUL: return Value::real(x * y);
    case OP_DIV:
      if (y == 0) fail("E_MATH", "不能除以零", "division by zero", line);
      return Value::real(x / y);
    case OP_MOD:
      if (y == 0) fail("E_MATH", "不能对零取模", "modulo by zero", line);
      return Value::real(std::fmod(x, y));
    case OP_POW: {
      double r = std::pow(x, y);
      if (a.type == Value::Int && b.type == Value::Int && b.i >= 0 &&
          r == std::floor(r) && std::fabs(r) < 9e15)
        return Value::integer((int64_t)r);
      return Value::real(r);
    }
  }
  fail("E_INTERNAL", "未知算术运算", "unknown arithmetic op", line);
}
static bool valuesEqual(const Value& a, const Value& b) {
  if (a.isNumber() && b.isNumber()) return a.asDouble() == b.asDouble();
  if (a.type != b.type) return false;
  switch (a.type) {
    case Value::Null: return true;
    case Value::Bool: return a.b == b.b;
    case Value::Text: return a.s == b.s;
    case Value::Array:
      if (a.arr->size() != b.arr->size()) return false;
      for (size_t i = 0; i < a.arr->size(); i++)
        if (!valuesEqual((*a.arr)[i], (*b.arr)[i])) return false;
      return true;
    case Value::Object:
      if (a.obj->size() != b.obj->size()) return false;
      for (auto& kv : *a.obj) {
        auto* p = objFind(b.obj, kv.first);
        if (!p || !valuesEqual(kv.second, *p)) return false;
      }
      return true;
    default: return false;
  }
}
static int compareValues(const Value& a, const Value& b, int line) {
  if (a.isNumber() && b.isNumber()) {
    double x = a.asDouble(), y = b.asDouble();
    return x < y ? -1 : x > y ? 1 : 0;
  }
  if (a.type == Value::Text && b.type == Value::Text)
    return a.s < b.s ? -1 : a.s > b.s ? 1 : 0;
  fail("E_TYPE", "无法比较 " + numErr(a, b), "cannot compare " + numErr(a, b), line);
}
static size_t utf8Len(const std::string& s) {
  size_t n = 0;
  for (unsigned char c : s) if ((c & 0xC0) != 0x80) n++;
  return n;
}
static Value indexValue(const Value& obj, const Value& idx, int line) {
  if (obj.type == Value::Array) {
    if (idx.type != Value::Int)
      fail("E_TYPE", "数组索引需要整数", "array index needs INT", line);
    int64_t i = idx.i < 0 ? (int64_t)obj.arr->size() + idx.i : idx.i;
    if (i < 0 || i >= (int64_t)obj.arr->size())
      fail("E_INDEX", "数组索引越界: " + std::to_string(idx.i) +
           "（长度 " + std::to_string(obj.arr->size()) + "）",
           "array index out of range: " + std::to_string(idx.i), line);
    return (*obj.arr)[(size_t)i];
  }
  if (obj.type == Value::Object) {
    if (idx.type != Value::Text)
      fail("E_TYPE", "对象索引需要文本键", "object index needs TEXT key", line);
    auto* p = objFind(obj.obj, idx.s);
    return p ? *p : Value::null();
  }
  if (obj.type == Value::Text && idx.type == Value::Int) {
    // codepoint indexing
    int64_t want = idx.i;
    size_t pos = 0; int64_t cur = 0;
    int64_t total = (int64_t)utf8Len(obj.s);
    if (want < 0) want += total;
    while (pos < obj.s.size()) {
      unsigned char c = obj.s[pos];
      size_t n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
      if (cur == want) return Value::text(obj.s.substr(pos, n));
      pos += n; cur++;
    }
    fail("E_INDEX", "文本索引越界", "text index out of range", line);
  }
  fail("E_TYPE", "不能对 " + obj.typeName() + " 取索引",
       "cannot index " + obj.typeName(), line);
}
static Value memberValue(const Value& obj, const std::string& name, int line) {
  if (obj.type == Value::Object) {
    auto* p = objFind(obj.obj, name);
    return p ? *p : Value::null();
  }
  if ((name == "length" || name == "len" || name == "size")) {
    if (obj.type == Value::Array) return Value::integer((int64_t)obj.arr->size());
    if (obj.type == Value::Text) return Value::integer((int64_t)utf8Len(obj.s));
    if (obj.type == Value::Object) return Value::integer((int64_t)obj.obj->size());
  }
  if (obj.type == Value::Array || obj.type == Value::Text)
    fail("E_MEMBER", obj.typeName() + " 没有成员 " + name,
         obj.typeName() + " has no member " + name, line);
  fail("E_TYPE", "不能访问 " + obj.typeName() + " 的成员",
       "cannot access member of " + obj.typeName(), line);
}

Value callValue(const Value& callee, const std::vector<Value>& args, int line) {
  if (callee.type == Value::Builtin) return callee.builtin->fn(args, line);
  if (callee.type == Value::Function) {
    auto& fn = callee.fn;
    if (args.size() != fn->params.size())
      fail("E_ARITY", "函数 " + fn->name + " 需要 " + std::to_string(fn->params.size()) +
           " 个参数，得到 " + std::to_string(args.size()),
           "function " + fn->name + " needs " + std::to_string(fn->params.size()) +
           " arguments, got " + std::to_string(args.size()), line);
    if (g_rt && g_rt->depth > 500)
      fail("E_STACK", "调用深度超限（可能无限递归）", "call depth exceeded (possible infinite recursion)", line);
    if (g_rt) g_rt->depth++;
    Value r;
    try { r = runChunk(fn->chunk, fn->globals, args); }
    catch (...) { if (g_rt) g_rt->depth--; throw; }
    if (g_rt) g_rt->depth--;
    return r;
  }
  fail("E_TYPE", callee.typeName() + " 不是可调用的函数",
       callee.typeName() + " is not callable", line);
}

// Builtin modules available via IMPORT math / science / text / json
static std::optional<Value> builtinModule(const std::string& name) {
  static const std::map<std::string, std::vector<std::string>> mods = {
    {"math", {"abs","sqrt","pow","exp","log","log10","sin","cos","tan","asin","acos","atan",
              "floor","ceil","round","min","max","derivative","integrate","mat_mul","det",
              "solve_linear","mean","median","stdev","variance","sum","PI","E"}},
    {"science", {"molar_mass","balance_equation","kinetic_energy","potential_energy","force",
                 "ohm_voltage","wave_speed","celsius_to_kelvin","SPEED_OF_LIGHT","GRAVITY",
                 "PLANCK","BOLTZMANN","AVOGADRO"}},
    {"text", {"upper","lower","trim","split","join","replace","substr","starts_with",
              "ends_with","contains","len"}},
    {"json", {"json_parse","json_stringify"}},
  };
  auto it = mods.find(name);
  if (it == mods.end()) return std::nullopt;
  auto tmp = makeGlobals(".");
  auto o = std::make_shared<std::vector<std::pair<std::string, Value>>>();
  for (auto& n : it->second) {
    auto v = tmp->vars.find(n);
    if (v != tmp->vars.end()) objSet(o, n, v->second);
  }
  return Value::object(o);
}

static Value moduleObject(const std::shared_ptr<Chunk>& chunk, GlobalsPtr g) {
  auto o = std::make_shared<std::vector<std::pair<std::string, Value>>>();
  if (!chunk->exports.empty()) {
    for (auto& name : chunk->exports) {
      auto it = g->vars.find(name);
      if (it != g->vars.end()) objSet(o, name, it->second);
    }
  } else {
    for (auto& kv : g->vars) {
      if (kv.second.type == Value::Builtin) continue;
      if (kv.first.rfind("__", 0) == 0) continue;
      if (kv.first == "PI" || kv.first == "E") continue;
      objSet(o, kv.first, kv.second);
    }
  }
  return Value::object(o);
}

static Value doImport(const std::string& name, const std::string& alias,
                      GlobalsPtr globals, int line) {
  std::string ext = extOf(name);
  std::string path;
  if (!ext.empty()) {
    path = joinPath(globals->dir, name);
    if (!fileExists(path)) path = name;
  } else {
    std::string a = joinPath(globals->dir, name + ".aijs");
    std::string b = joinPath(globals->dir, name + ".aicl");
    if (fileExists(a)) path = a;
    else if (fileExists(b)) path = b;
    else if (auto mod = builtinModule(name)) {
      if (!alias.empty()) globals->vars[alias] = *mod;
      else for (auto& kv : *mod->obj) globals->vars[kv.first] = kv.second;
      return *mod;
    } else {
      fail("E_IMPORT", "找不到模块: " + name + "（试过 " + name + ".aijs / " + name + ".aicl）",
           "module not found: " + name, line);
    }
  }
  if (g_rt) {
    auto cached = g_rt->moduleCache.find(path);
    if (cached != g_rt->moduleCache.end()) {
      // re-derive object from cached globals (exports unknown -> all user vars)
      auto o = std::make_shared<std::vector<std::pair<std::string, Value>>>();
      for (auto& kv : cached->second->vars) {
        if (kv.second.type == Value::Builtin) continue;
        if (kv.first.rfind("__", 0) == 0) continue;
        if (kv.first == "PI" || kv.first == "E") continue;
        objSet(o, kv.first, kv.second);
      }
      Value obj = Value::object(o);
      if (!alias.empty()) globals->vars[alias] = obj;
      else for (auto& kv : *o) globals->vars[kv.first] = kv.second;
      return obj;
    }
  }
  // WF-A1 patch: IMPORT confined to Runtime.fileRoot when set.
  if (g_rt && !g_rt->fileRoot.empty()) {
    std::error_code ec;
    auto root = std::filesystem::weakly_canonical(g_rt->fileRoot, ec);
    auto abs = std::filesystem::weakly_canonical(
        std::filesystem::absolute(path, ec), ec);
    std::string rs = root.string(), as = abs.string();
    if (as != rs && as.rfind(rs + "/", 0) != 0)
      fail("E_SANDBOX_PATH", "AICL_SANDBOX_PATH_DENIED: import outside script dir: " + name,
           "AICL_SANDBOX_PATH_DENIED: import outside script dir: " + name, line);
  }
  bool ok = false;
  std::string bytes = readFileBytes(path, ok);
  if (!ok) fail("E_IMPORT", "无法读取模块文件: " + path, "cannot read module file: " + path, line);
  std::shared_ptr<Chunk> chunk;
  std::string e2 = extOf(path);
  if (e2 == ".aicb" || e2 == ".aiclib") {
    chunk = deserializeChunk(bytes);
  } else if (e2 == ".aijs" || e2 == ".aicl") {
    // .aijs and .aicl go through the identical pipeline (SPEC §2)
    auto toks = lex(bytes, path);
    auto ast = parse(toks, path);
    auto diags = semanticCheck(ast, path);
    if (!diags.empty()) throw diags[0];
    chunk = compile(ast, "<module>");
  } else {
    fail("E_IMPORT", "不支持的模块格式: " + path, "unsupported module format: " + path, line);
  }
  auto mg = makeGlobals(dirOf(path));
  if (g_rt) g_rt->moduleCache[path] = mg;
  runChunk(chunk, mg);
  Value obj = moduleObject(chunk, mg);
  if (!alias.empty()) globals->vars[alias] = obj;
  else for (auto& kv : *obj.obj) globals->vars[kv.first] = kv.second;
  return obj;
}

Value runChunk(const std::shared_ptr<Chunk>& chunk, GlobalsPtr globals,
               const std::vector<Value>& args) {
  std::vector<Value> locals(std::max(chunk->localCount, (int)args.size()));
  for (size_t i = 0; i < args.size() && i < locals.size(); i++) locals[i] = args[i];
  std::vector<Value> stack;
  struct Handler { int addr; size_t stackSize; };
  std::vector<Handler> handlers;
  size_t ip = 0;
  auto pop = [&]() { Value v = stack.back(); stack.pop_back(); return v; };
  auto constText = [&](int idx) -> const std::string& { return chunk->constants[idx].s; };

  uint64_t wfSteps = 0;  // WF-A1 patch: periodic host-cancel check
  while (ip < chunk->code.size()) {
    if ((++wfSteps & 0x3FF) == 0 && g_rt && g_rt->cancelFlag &&
        g_rt->cancelFlag->load(std::memory_order_relaxed))
      fail("E_TIMEOUT", "AICL_SANDBOX_TIMEOUT: host terminated script",
           "AICL_SANDBOX_TIMEOUT: host terminated script");
    Instr in = chunk->code[ip++];
    try {
      switch (in.op) {
        case OP_CONST: stack.push_back(chunk->constants[in.arg]); break;
        case OP_NULL: stack.push_back(Value::null()); break;
        case OP_TRUE: stack.push_back(Value::boolean(true)); break;
        case OP_FALSE: stack.push_back(Value::boolean(false)); break;
        case OP_POP: pop(); break;
        case OP_DUP: stack.push_back(stack.back()); break;
        case OP_LOAD_LOCAL: stack.push_back(locals[in.arg]); break;
        case OP_STORE_LOCAL: locals[in.arg] = pop(); break;
        case OP_LOAD_GLOBAL: {
          std::lock_guard<std::mutex> lock(g_globalsMutex);
          auto it = globals->vars.find(constText(in.arg));
          if (it == globals->vars.end())
            fail("E_NAME", "未定义的变量: " + constText(in.arg),
                 "undefined variable: " + constText(in.arg), in.line);
          stack.push_back(it->second);
          break;
        }
        case OP_STORE_GLOBAL: {
          Value v = pop();
          std::lock_guard<std::mutex> lock(g_globalsMutex);
          if (globals->isConst[constText(in.arg)])
            fail("E_CONST", "不能给常量 " + constText(in.arg) + " 赋值",
                 "cannot assign to constant " + constText(in.arg), in.line);
          globals->vars[constText(in.arg)] = v;
          break;
        }
        case OP_DEFINE_GLOBAL: {
          Value v = pop();
          std::lock_guard<std::mutex> lock(g_globalsMutex);
          const std::string& name = constText(in.arg);
          if (globals->isConst[name] && globals->vars.count(name))
            fail("E_CONST", "常量 " + name + " 不能重新定义",
                 "constant " + name + " cannot be redefined", in.line);
          globals->vars[name] = v;
          int tag = in.arg2 & 0xFF;
          if (tag >= 1 && tag <= 4) globals->typeTag[name] = tag;
          if (in.arg2 & 256) globals->isConst[name] = true;
          if (in.arg2 & 512 &&
              std::find(globals->exports.begin(), globals->exports.end(), name) == globals->exports.end())
            globals->exports.push_back(name);
          break;
        }
        case OP_CHECK_TYPE: {
          Value& v = stack.back();
          int tag = in.arg;
          bool ok = (tag == 1 && v.type == Value::Int) ||
                    (tag == 2 && v.isNumber()) ||
                    (tag == 3 && v.type == Value::Text) ||
                    (tag == 4 && v.type == Value::Bool);
          if (!ok) {
            static const char* names[] = {"", "INT", "FLOAT", "TEXT", "BOOL"};
            fail("E_TYPE", std::string("类型不符：需要 ") + names[tag] + "，得到 " + v.typeName(),
                 std::string("type mismatch: need ") + names[tag] + ", got " + v.typeName(), in.line);
          }
          if (tag == 2 && v.type == Value::Int) v = Value::real((double)v.i);
          break;
        }
        case OP_CALL: {
          std::vector<Value> cargs(in.arg);
          for (int i = in.arg - 1; i >= 0; i--) cargs[i] = pop();
          Value callee = pop();
          stack.push_back(callValue(callee, cargs, in.line));
          break;
        }
        case OP_CALL_METHOD: {
          std::vector<Value> cargs(in.arg2);
          for (int i = in.arg2 - 1; i >= 0; i--) cargs[i] = pop();
          Value obj = pop();
          const std::string& name = constText(in.arg);
          Value result;
          bool done = false;
          if (obj.type == Value::Object) {
            auto* p = objFind(obj.obj, name);
            if (p && (p->type == Value::Function || p->type == Value::Builtin)) {
              result = callValue(*p, cargs, in.line);
              done = true;
            }
          }
          if (!done) {
            std::lock_guard<std::mutex> lock(g_globalsMutex);
            auto it = globals->vars.find(name);
            if (it != globals->vars.end() && it->second.type == Value::Builtin) {
              std::vector<Value> all;
              all.push_back(obj);
              all.insert(all.end(), cargs.begin(), cargs.end());
              result = it->second.builtin->fn(all, in.line);
              done = true;
            }
          }
          if (!done)
            fail("E_MEMBER", obj.typeName() + " 没有方法 " + name,
                 obj.typeName() + " has no method " + name, in.line);
          stack.push_back(result);
          break;
        }
        case OP_RETURN: return stack.empty() ? Value::null() : pop();
        case OP_JUMP: ip = (size_t)in.arg; break;
        case OP_JUMP_IF_FALSE: if (!pop().truthy()) ip = (size_t)in.arg; break;
        case OP_JUMP_IF_TRUE: if (pop().truthy()) ip = (size_t)in.arg; break;
        case OP_ADD: case OP_SUB: case OP_MUL: case OP_DIV: case OP_MOD: case OP_POW: {
          Value b = pop(), a = pop();
          stack.push_back(arith(in.op, a, b, in.line));
          break;
        }
        case OP_NEG: {
          Value a = pop();
          if (a.type == Value::Int) stack.push_back(Value::integer(-a.i));
          else if (a.type == Value::Float) stack.push_back(Value::real(-a.f));
          else fail("E_TYPE", "负号需要数字", "unary minus needs a number", in.line);
          break;
        }
        case OP_NOT: stack.push_back(Value::boolean(!pop().truthy())); break;
        case OP_EQ: { Value b = pop(), a = pop(); stack.push_back(Value::boolean(valuesEqual(a, b))); break; }
        case OP_NE: { Value b = pop(), a = pop(); stack.push_back(Value::boolean(!valuesEqual(a, b))); break; }
        case OP_LT: { Value b = pop(), a = pop(); stack.push_back(Value::boolean(compareValues(a, b, in.line) < 0)); break; }
        case OP_LE: { Value b = pop(), a = pop(); stack.push_back(Value::boolean(compareValues(a, b, in.line) <= 0)); break; }
        case OP_GT: { Value b = pop(), a = pop(); stack.push_back(Value::boolean(compareValues(a, b, in.line) > 0)); break; }
        case OP_GE: { Value b = pop(), a = pop(); stack.push_back(Value::boolean(compareValues(a, b, in.line) >= 0)); break; }
        case OP_BUILD_ARRAY: {
          auto arr = std::make_shared<std::vector<Value>>(in.arg);
          for (int i = in.arg - 1; i >= 0; i--) (*arr)[i] = pop();
          stack.push_back(Value::array(arr));
          break;
        }
        case OP_BUILD_OBJECT: {
          auto obj = std::make_shared<std::vector<std::pair<std::string, Value>>>();
          std::vector<std::pair<std::string, Value>> items(in.arg);
          for (int i = in.arg - 1; i >= 0; i--) {
            Value v = pop(); Value key = pop();
            items[i] = {key.s, v};
          }
          for (auto& kv : items) objSet(obj, kv.first, kv.second);
          stack.push_back(Value::object(obj));
          break;
        }
        case OP_INDEX: { Value idx = pop(), obj = pop(); stack.push_back(indexValue(obj, idx, in.line)); break; }
        case OP_STORE_INDEX: {
          Value v = pop(), idx = pop(), obj = pop();
          if (obj.type == Value::Array && idx.type == Value::Int) {
            int64_t i = idx.i < 0 ? (int64_t)obj.arr->size() + idx.i : idx.i;
            if (i < 0) fail("E_INDEX", "数组索引越界", "array index out of range", in.line);
            if (i >= (int64_t)obj.arr->size()) obj.arr->resize((size_t)i + 1);
            (*obj.arr)[(size_t)i] = v;
          } else if (obj.type == Value::Object && idx.type == Value::Text) {
            objSet(obj.obj, idx.s, v);
          } else fail("E_TYPE", "不能对 " + obj.typeName() + " 赋值索引",
                      "cannot assign index on " + obj.typeName(), in.line);
          break;
        }
        case OP_MEMBER: { Value obj = pop(); stack.push_back(memberValue(obj, constText(in.arg), in.line)); break; }
        case OP_STORE_MEMBER: {
          Value v = pop(), obj = pop();
          if (obj.type != Value::Object)
            fail("E_TYPE", "不能给 " + obj.typeName() + " 设置成员",
                 "cannot set member on " + obj.typeName(), in.line);
          objSet(obj.obj, constText(in.arg), v);
          break;
        }
        case OP_PRINT: {
          std::vector<Value> vals(in.arg);
          for (int i = in.arg - 1; i >= 0; i--) vals[i] = pop();
          std::string line;
          for (int i = 0; i < in.arg; i++) {
            if (i) line += " ";
            line += vals[i].display();
          }
          line += "\n";
          std::fwrite(line.data(), 1, line.size(), stdout);
          std::fflush(stdout);
          break;
        }
        case OP_THROW: {
          Value v = pop();
          g_throwValue = v;
          Error e("E_THROW", v.display(), v.display(), in.line);
          e.isThrowValue = true;
          e.payload = v.display();
          throw e;
        }
        case OP_PUSH_HANDLER: handlers.push_back({in.arg, stack.size()}); break;
        case OP_POP_HANDLER: if (!handlers.empty()) handlers.pop_back(); break;
        case OP_MAKE_FUNCTION: {
          auto sub = chunk->functions[in.arg];
          auto fn = std::make_shared<FunctionObj>();
          fn->name = sub->name;
          fn->params = sub->params;
          fn->chunk = sub;
          fn->globals = globals;
          stack.push_back(Value::function(fn));
          break;
        }
        case OP_IMPORT: {
          std::string alias = in.arg2 >= 0 ? constText(in.arg2) : "";
          doImport(constText(in.arg), alias, globals, in.line);
          break;
        }
        case OP_MODULE: {
          auto sub = chunk->functions[in.arg2];
          auto mg = makeGlobals(globals->dir);
          runChunk(sub, mg);
          globals->vars[constText(in.arg)] = moduleObject(sub, mg);
          break;
        }
        case OP_AI: {
          Value prompt = pop();
          std::string spec = constText(in.arg);
          size_t p1 = spec.find('|'), p2 = spec.find('|', p1 + 1);
          std::string kind = spec.substr(0, p1);
          std::string inten = spec.substr(p1 + 1, p2 - p1 - 1);
          std::string back = spec.substr(p2 + 1);
          stack.push_back(aiInstruction(kind, prompt.display(), inten, back, in.line));
          break;
        }
        case OP_NETWORK: {
          std::vector<Value> nargs(in.arg2);
          for (int i = in.arg2 - 1; i >= 0; i--) nargs[i] = pop();
          stack.push_back(networkOp(constText(in.arg), nargs, in.line));
          break;
        }
        default:
          fail("E_INTERNAL", "未知指令", "unknown opcode", in.line);
      }
    } catch (Error& e) {
      // WF-A1 patch: host timeout/sandbox denial cannot be caught by
      // script TRY/CATCH (else a loop could swallow its termination).
      if (e.code == "E_TIMEOUT" || e.code == "E_SANDBOX_PATH") throw;
      if (handlers.empty()) throw;
      Handler h = handlers.back();
      handlers.pop_back();
      stack.resize(h.stackSize);
      if (e.isThrowValue && g_throwValue) {
        stack.push_back(*g_throwValue);
        g_throwValue.reset();
      } else {
        auto o = std::make_shared<std::vector<std::pair<std::string, Value>>>();
        objSet(o, "code", Value::text(e.code));
        objSet(o, "message", Value::text(e.zh));
        objSet(o, "message_en", Value::text(e.en));
        objSet(o, "line", Value::integer(e.line));
        stack.push_back(Value::object(o));
      }
      ip = (size_t)h.addr;
    }
  }
  return Value::null();
}

}  // namespace aicl
