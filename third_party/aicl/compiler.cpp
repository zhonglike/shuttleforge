#include "aicl.hpp"
#include <map>
#include <set>

namespace aicl {
namespace {

struct Compiler {
  std::shared_ptr<Chunk> chunk = std::make_shared<Chunk>();
  bool inFunction = false;
  std::vector<std::string> locals;
  std::map<std::string, int> localTypes;
  std::map<std::string, int> globalTypes;
  struct Loop { std::vector<int> breaks, continues; int handlerDepth; };
  std::vector<Loop> loops;
  int handlerDepth = 0;
  int tempCounter = 0;

  int emit(uint8_t op, int32_t arg = 0, int32_t arg2 = 0, int line = 0) {
    chunk->code.push_back({op, arg, arg2, line});
    return (int)chunk->code.size() - 1;
  }
  void patch(int at, int target) { chunk->code[at].arg = target; }
  int here() { return (int)chunk->code.size(); }

  int constIdx(const Value& v) {
    for (size_t i = 0; i < chunk->constants.size(); i++) {
      const Value& c = chunk->constants[i];
      if (c.type != v.type) continue;
      if (v.type == Value::Int && c.i == v.i) return (int)i;
      if (v.type == Value::Float && c.f == v.f) return (int)i;
      if (v.type == Value::Text && c.s == v.s) return (int)i;
      if (v.type == Value::Bool && c.b == v.b) return (int)i;
    }
    chunk->constants.push_back(v);
    return (int)chunk->constants.size() - 1;
  }
  int textConst(const std::string& s) { return constIdx(Value::text(s)); }

  int resolveLocal(const std::string& name) {
    for (int i = (int)locals.size() - 1; i >= 0; i--)
      if (locals[i] == name) return i;
    return -1;
  }
  int defineLocal(const std::string& name, int typeTag) {
    int slot = resolveLocal(name);
    if (slot < 0) { locals.push_back(name); slot = (int)locals.size() - 1; }
    if (typeTag >= 1 && typeTag <= 4) localTypes[name] = typeTag;
    chunk->localCount = std::max(chunk->localCount, (int)locals.size());
    return slot;
  }
  std::string tempName() { return "__aicl_tmp" + std::to_string(tempCounter++); }
  // store top-of-stack into a fresh temp, return its name
  std::string storeTemp(int line) {
    std::string n = tempName();
    if (inFunction) emit(OP_STORE_LOCAL, defineLocal(n, 0), 0, line);
    else emit(OP_DEFINE_GLOBAL, textConst(n), 0, line);
    return n;
  }
  void loadVar(const std::string& name, int line) {
    int slot = inFunction ? resolveLocal(name) : -1;
    if (slot >= 0) emit(OP_LOAD_LOCAL, slot, 0, line);
    else emit(OP_LOAD_GLOBAL, textConst(name), 0, line);
  }
  void storeVar(const std::string& name, int line) {
    int slot = inFunction ? resolveLocal(name) : -1;
    if (slot >= 0) {
      auto it = localTypes.find(name);
      if (it != localTypes.end()) emit(OP_CHECK_TYPE, it->second, 0, line);
      emit(OP_STORE_LOCAL, slot, 0, line);
    } else {
      auto it = globalTypes.find(name);
      if (it != globalTypes.end()) emit(OP_CHECK_TYPE, it->second, 0, line);
      emit(OP_STORE_GLOBAL, textConst(name), 0, line);
    }
  }

  std::shared_ptr<Chunk> compileFunction(const NodePtr& n, const std::string& name, bool moduleBody = false) {
    Compiler sub;
    sub.inFunction = !moduleBody;  // MODULE body decls are module globals
    sub.chunk->name = name;
    sub.chunk->params = n->names;
    for (auto& p : n->names) sub.defineLocal(p, 0);
    sub.compileNode(n->kids[0]);
    sub.emit(OP_NULL, 0, 0, n->line);
    sub.emit(OP_RETURN, 0, 0, n->line);
    chunk->functions.push_back(sub.chunk);
    return sub.chunk;
  }

  void compileNode(const NodePtr& n) {
    const std::string& k = n->kind;
    int ln = n->line;
    if (k == "block") { for (auto& c : n->kids) compileNode(c); return; }
    if (k == "decl") {
      int tag = (int)n->i;
      if (!n->kids.empty()) compileExpr(n->kids[0]);
      else emit(OP_NULL, 0, 0, ln);
      if (tag >= 1 && tag <= 4) emit(OP_CHECK_TYPE, tag, 0, ln);
      bool exported = !n->names.empty() && n->names[0] == "export";
      if (inFunction) {
        emit(OP_STORE_LOCAL, defineLocal(n->text, tag), 0, ln);
      } else {
        if (tag >= 1 && tag <= 4) globalTypes[n->text] = tag;
        int flags = tag | (tag == 5 ? 256 : 0) | (exported ? 512 : 0);
        emit(OP_DEFINE_GLOBAL, textConst(n->text), flags, ln);
        if (exported) chunk->exports.push_back(n->text);
      }
      return;
    }
    if (k == "funcdecl" || k == "operatordecl") {
      std::string fname = k == "operatordecl" ? "__op_" + n->text : n->text;
      compileFunction(n, fname);
      emit(OP_MAKE_FUNCTION, (int)chunk->functions.size() - 1, 0, ln);
      if (inFunction && k == "funcdecl") {
        emit(OP_STORE_LOCAL, defineLocal(n->text, 0), 0, ln);
      } else {
        int flags = (n->i == 1 ? 512 : 0);
        emit(OP_DEFINE_GLOBAL, textConst(fname), flags, ln);
        if (n->i == 1) chunk->exports.push_back(n->text);
      }
      return;
    }
    if (k == "print") {
      for (auto& e : n->kids) compileExpr(e);
      emit(OP_PRINT, (int)n->kids.size(), 0, ln);
      return;
    }
    if (k == "exprstmt") { compileExpr(n->kids[0]); emit(OP_POP, 0, 0, ln); return; }
    if (k == "assign") { compileAssign(n); return; }
    if (k == "if") {
      compileExpr(n->kids[0]);
      int jf = emit(OP_JUMP_IF_FALSE, 0, 0, ln);
      compileNode(n->kids[1]);
      if (n->kids.size() > 2) {
        int j = emit(OP_JUMP, 0, 0, ln);
        patch(jf, here());
        compileNode(n->kids[2]);
        patch(j, here());
      } else patch(jf, here());
      return;
    }
    if (k == "while") {
      int head = here();
      compileExpr(n->kids[0]);
      int jf = emit(OP_JUMP_IF_FALSE, 0, 0, ln);
      loops.push_back({{}, {}, handlerDepth});
      compileNode(n->kids[1]);
      Loop lp = loops.back(); loops.pop_back();
      for (int c : lp.continues) patch(c, head);
      emit(OP_JUMP, head, 0, ln);
      patch(jf, here());
      for (int b : lp.breaks) patch(b, here());
      return;
    }
    if (k == "forrange") {
      if (n->i == 1) {  // PARALLEL FOR -> __parallel_for(start,end,step,fn)
        loadVar("__parallel_for", ln);
        compileExpr(n->kids[0]);
        compileExpr(n->kids[1]);
        compileExpr(n->kids[2]);
        auto fn = std::make_shared<Node>();
        fn->kind = "funcexpr"; fn->line = ln; fn->names = {n->text};
        fn->kids = {n->kids[3]};
        compileFunction(fn, "__parallel_body");
        emit(OP_MAKE_FUNCTION, (int)chunk->functions.size() - 1, 0, ln);
        emit(OP_CALL, 4, 0, ln);
        emit(OP_POP, 0, 0, ln);
        return;
      }
      // var = start; temps end/step
      compileExpr(n->kids[0]);
      if (inFunction) emit(OP_STORE_LOCAL, defineLocal(n->text, 0), 0, ln);
      else emit(OP_DEFINE_GLOBAL, textConst(n->text), 0, ln);
      compileExpr(n->kids[1]);
      std::string endT = storeTemp(ln);
      compileExpr(n->kids[2]);
      std::string stepT = storeTemp(ln);
      int head = here();
      loadVar(stepT, ln);
      emit(OP_CONST, constIdx(Value::integer(0)), 0, ln);
      emit(OP_GE, 0, 0, ln);
      int jfNeg = emit(OP_JUMP_IF_FALSE, 0, 0, ln);
      loadVar(n->text, ln); loadVar(endT, ln); emit(OP_LE, 0, 0, ln);
      int jCond = emit(OP_JUMP, 0, 0, ln);
      patch(jfNeg, here());
      loadVar(n->text, ln); loadVar(endT, ln); emit(OP_GE, 0, 0, ln);
      patch(jCond, here());
      int jf = emit(OP_JUMP_IF_FALSE, 0, 0, ln);
      loops.push_back({{}, {}, handlerDepth});
      compileNode(n->kids[3]);
      Loop lp = loops.back(); loops.pop_back();
      for (int c : lp.continues) patch(c, here());
      loadVar(n->text, ln); loadVar(stepT, ln); emit(OP_ADD, 0, 0, ln);
      storeVar(n->text, ln);
      emit(OP_JUMP, head, 0, ln);
      patch(jf, here());
      for (int b : lp.breaks) patch(b, here());
      return;
    }
    if (k == "forin") {
      compileExpr(n->kids[0]);
      std::string iterT = storeTemp(ln);
      emit(OP_CONST, constIdx(Value::integer(0)), 0, ln);
      std::string idxT = storeTemp(ln);
      int head = here();
      loadVar(idxT, ln);
      loadVar(iterT, ln);
      emit(OP_MEMBER, textConst("length"), 0, ln);
      emit(OP_LT, 0, 0, ln);
      int jf = emit(OP_JUMP_IF_FALSE, 0, 0, ln);
      loadVar(iterT, ln); loadVar(idxT, ln); emit(OP_INDEX, 0, 0, ln);
      if (inFunction) emit(OP_STORE_LOCAL, defineLocal(n->text, 0), 0, ln);
      else emit(OP_DEFINE_GLOBAL, textConst(n->text), 0, ln);
      loops.push_back({{}, {}, handlerDepth});
      compileNode(n->kids[1]);
      Loop lp = loops.back(); loops.pop_back();
      for (int c : lp.continues) patch(c, here());
      loadVar(idxT, ln);
      emit(OP_CONST, constIdx(Value::integer(1)), 0, ln);
      emit(OP_ADD, 0, 0, ln);
      storeVar(idxT, ln);
      emit(OP_JUMP, head, 0, ln);
      patch(jf, here());
      for (int b : lp.breaks) patch(b, here());
      return;
    }
    if (k == "break" || k == "continue") {
      if (loops.empty())
        fail("E_PARSE", "BREAK/CONTINUE 只能在循环内使用", "BREAK/CONTINUE outside loop", ln);
      for (int i = handlerDepth; i > loops.back().handlerDepth; i--)
        emit(OP_POP_HANDLER, 0, 0, ln);
      int j = emit(OP_JUMP, 0, 0, ln);
      (k == "break" ? loops.back().breaks : loops.back().continues).push_back(j);
      return;
    }
    if (k == "return") {
      if (!n->kids.empty()) compileExpr(n->kids[0]);
      else emit(OP_NULL, 0, 0, ln);
      emit(OP_RETURN, 0, 0, ln);
      return;
    }
    if (k == "module") {
      auto fn = std::make_shared<Node>();
      fn->kind = "funcexpr"; fn->line = ln; fn->kids = {n->kids[0]};
      compileFunction(fn, n->text, true);
      emit(OP_MODULE, textConst(n->text), (int)chunk->functions.size() - 1, ln);
      return;
    }
    if (k == "import") {
      int alias = n->names.empty() ? -1 : textConst(n->names[0]);
      emit(OP_IMPORT, textConst(n->text), alias, ln);
      return;
    }
    if (k == "try") {
      int push = emit(OP_PUSH_HANDLER, 0, 0, ln);
      handlerDepth++;
      compileNode(n->kids[0]);
      handlerDepth--;
      emit(OP_POP_HANDLER, 0, 0, ln);
      int j = emit(OP_JUMP, 0, 0, ln);
      patch(push, here());
      // error value is on stack
      if (!n->text.empty()) {
        if (inFunction) emit(OP_STORE_LOCAL, defineLocal(n->text, 0), 0, ln);
        else emit(OP_DEFINE_GLOBAL, textConst(n->text), 0, ln);
      } else emit(OP_POP, 0, 0, ln);
      compileNode(n->kids[1]);
      patch(j, here());
      return;
    }
    if (k == "throw") { compileExpr(n->kids[0]); emit(OP_THROW, 0, 0, ln); return; }
    if (k == "networkstmt") {
      emit(OP_NETWORK, textConst(n->text), 0, ln);
      emit(OP_POP, 0, 0, ln);
      return;
    }
    fail("E_INTERNAL", "未知语法节点: " + k, "unknown AST node: " + k, ln);
  }

  void compileAssign(const NodePtr& n) {
    auto target = n->kids[0];
    int ln = n->line;
    std::string op = n->text;
    auto emitOp = [&]() {
      uint8_t o = op == "+" ? OP_ADD : op == "-" ? OP_SUB : op == "*" ? OP_MUL : OP_DIV;
      emit(o, 0, 0, ln);
    };
    if (target->kind == "var") {
      if (!op.empty()) loadVar(target->text, ln);
      compileExpr(n->kids[1]);
      if (!op.empty()) emitOp();
      storeVar(target->text, ln);
      return;
    }
    if (target->kind == "index") {
      compileExpr(target->kids[0]);
      std::string objT = storeTemp(ln);
      compileExpr(target->kids[1]);
      std::string idxT = storeTemp(ln);
      loadVar(objT, ln); loadVar(idxT, ln);
      if (!op.empty()) {
        loadVar(objT, ln); loadVar(idxT, ln); emit(OP_INDEX, 0, 0, ln);
        compileExpr(n->kids[1]); emitOp();
      } else compileExpr(n->kids[1]);
      emit(OP_STORE_INDEX, 0, 0, ln);
      return;
    }
    if (target->kind == "member") {
      compileExpr(target->kids[0]);
      std::string objT = storeTemp(ln);
      loadVar(objT, ln);
      if (!op.empty()) {
        loadVar(objT, ln); emit(OP_MEMBER, textConst(target->text), 0, ln);
        compileExpr(n->kids[1]); emitOp();
      } else compileExpr(n->kids[1]);
      emit(OP_STORE_MEMBER, textConst(target->text), 0, ln);
      return;
    }
    fail("E_PARSE", "赋值目标无效", "invalid assignment target", ln);
  }

  void compileExpr(const NodePtr& n) {
    const std::string& k = n->kind;
    int ln = n->line;
    if (k == "int") { emit(OP_CONST, constIdx(Value::integer(n->i)), 0, ln); return; }
    if (k == "float") { emit(OP_CONST, constIdx(Value::real(n->f)), 0, ln); return; }
    if (k == "text") { emit(OP_CONST, textConst(n->text), 0, ln); return; }
    if (k == "bool") { emit(n->i ? OP_TRUE : OP_FALSE, 0, 0, ln); return; }
    if (k == "null") { emit(OP_NULL, 0, 0, ln); return; }
    if (k == "var") { loadVar(n->text, ln); return; }
    if (k == "array") {
      for (auto& e : n->kids) compileExpr(e);
      emit(OP_BUILD_ARRAY, (int)n->kids.size(), 0, ln);
      return;
    }
    if (k == "object") {
      for (size_t i = 0; i < n->kids.size(); i++) {
        emit(OP_CONST, textConst(n->names[i]), 0, ln);
        compileExpr(n->kids[i]);
      }
      emit(OP_BUILD_OBJECT, (int)n->kids.size(), 0, ln);
      return;
    }
    if (k == "unary") {
      compileExpr(n->kids[0]);
      emit(n->text == "-" ? OP_NEG : OP_NOT, 0, 0, ln);
      return;
    }
    if (k == "binary") {
      const std::string& op = n->text;
      if (op == "AND") {
        compileExpr(n->kids[0]);
        int jf = emit(OP_JUMP_IF_FALSE, 0, 0, ln);
        compileExpr(n->kids[1]);
        int j = emit(OP_JUMP, 0, 0, ln);
        patch(jf, here()); emit(OP_FALSE, 0, 0, ln);
        patch(j, here());
        return;
      }
      if (op == "OR") {
        compileExpr(n->kids[0]);
        int jt = emit(OP_JUMP_IF_TRUE, 0, 0, ln);
        compileExpr(n->kids[1]);
        int j = emit(OP_JUMP, 0, 0, ln);
        patch(jt, here()); emit(OP_TRUE, 0, 0, ln);
        patch(j, here());
        return;
      }
      if (op.rfind("custom:", 0) == 0) {
        loadVar("__op_" + op.substr(7), ln);
        compileExpr(n->kids[0]);
        compileExpr(n->kids[1]);
        emit(OP_CALL, 2, 0, ln);
        return;
      }
      compileExpr(n->kids[0]);
      compileExpr(n->kids[1]);
      uint8_t o = op == "+" ? OP_ADD : op == "-" ? OP_SUB : op == "*" ? OP_MUL :
                  op == "/" ? OP_DIV : op == "%" ? OP_MOD : op == "^" ? OP_POW :
                  op == "==" ? OP_EQ : op == "!=" ? OP_NE : op == "<" ? OP_LT :
                  op == "<=" ? OP_LE : op == ">" ? OP_GT : OP_GE;
      emit(o, 0, 0, ln);
      return;
    }
    if (k == "ternary") {
      compileExpr(n->kids[0]);
      int jf = emit(OP_JUMP_IF_FALSE, 0, 0, ln);
      compileExpr(n->kids[1]);
      int j = emit(OP_JUMP, 0, 0, ln);
      patch(jf, here());
      compileExpr(n->kids[2]);
      patch(j, here());
      return;
    }
    if (k == "call") {
      compileExpr(n->kids[0]);
      for (size_t i = 1; i < n->kids.size(); i++) compileExpr(n->kids[i]);
      emit(OP_CALL, (int)n->kids.size() - 1, 0, ln);
      return;
    }
    if (k == "method") {
      compileExpr(n->kids[0]);
      for (size_t i = 1; i < n->kids.size(); i++) compileExpr(n->kids[i]);
      emit(OP_CALL_METHOD, textConst(n->text), (int)n->kids.size() - 1, ln);
      return;
    }
    if (k == "index") {
      compileExpr(n->kids[0]);
      compileExpr(n->kids[1]);
      emit(OP_INDEX, 0, 0, ln);
      return;
    }
    if (k == "member") {
      compileExpr(n->kids[0]);
      emit(OP_MEMBER, textConst(n->text), 0, ln);
      return;
    }
    if (k == "funcexpr") {
      compileFunction(n, n->text.empty() ? "<anonymous>" : n->text);
      emit(OP_MAKE_FUNCTION, (int)chunk->functions.size() - 1, 0, ln);
      return;
    }
    if (k == "ai") {
      compileExpr(n->kids[0]);
      std::string spec = n->text + "|" + n->names[0] + "|" + n->names[1];
      emit(OP_AI, textConst(spec), 0, ln);
      return;
    }
    if (k == "network") {
      for (auto& e : n->kids) compileExpr(e);
      emit(OP_NETWORK, textConst(n->text), (int)n->kids.size(), ln);
      return;
    }
    fail("E_INTERNAL", "未知表达式节点: " + k, "unknown expression node: " + k, ln);
  }
};

// ---- .aicb serialization (deterministic, no source filename) ----
struct Writer {
  std::string out;
  void u8(uint8_t v) { out += (char)v; }
  void u32(uint32_t v) { for (int i = 0; i < 4; i++) out += (char)(v >> (i * 8)); }
  void i32(int32_t v) { u32((uint32_t)v); }
  void i64(int64_t v) { for (int i = 0; i < 8; i++) out += (char)((uint64_t)v >> (i * 8)); }
  void f64(double v) { uint64_t u; std::memcpy(&u, &v, 8); i64((int64_t)u); }
  void str(const std::string& s) { u32((uint32_t)s.size()); out += s; }
};
void writeChunk(Writer& w, const Chunk& c) {
  w.str(c.name);
  w.i32(c.localCount);
  w.u32((uint32_t)c.params.size());
  for (auto& p : c.params) w.str(p);
  w.u32((uint32_t)c.exports.size());
  for (auto& e : c.exports) w.str(e);
  w.u32((uint32_t)c.constants.size());
  for (auto& v : c.constants) {
    w.u8((uint8_t)v.type);
    if (v.type == Value::Bool) w.u8(v.b ? 1 : 0);
    else if (v.type == Value::Int) w.i64(v.i);
    else if (v.type == Value::Float) w.f64(v.f);
    else if (v.type == Value::Text) w.str(v.s);
  }
  w.u32((uint32_t)c.code.size());
  for (auto& in : c.code) { w.u8(in.op); w.i32(in.arg); w.i32(in.arg2); w.i32(in.line); }
  w.u32((uint32_t)c.functions.size());
  for (auto& f : c.functions) writeChunk(w, *f);
}
struct Reader {
  const char* p; const char* end;
  void need(size_t n) { if ((size_t)(end - p) < n) fail("E_BYTECODE", "字节码损坏或截断", "corrupt or truncated bytecode"); }
  uint8_t u8() { need(1); return (uint8_t)*p++; }
  uint32_t u32() { need(4); uint32_t v = 0; for (int i = 0; i < 4; i++) v |= (uint32_t)(uint8_t)p[i] << (i * 8); p += 4; return v; }
  int32_t i32() { return (int32_t)u32(); }
  int64_t i64() { need(8); uint64_t v = 0; for (int i = 0; i < 8; i++) v |= (uint64_t)(uint8_t)p[i] << (i * 8); p += 8; return (int64_t)v; }
  double f64() { uint64_t u = (uint64_t)i64(); double d; std::memcpy(&d, &u, 8); return d; }
  std::string str() { uint32_t n = u32(); need(n); std::string s(p, p + n); p += n; return s; }
};
std::shared_ptr<Chunk> readChunk(Reader& r, int depth) {
  if (depth > 64) fail("E_BYTECODE", "字节码嵌套过深", "bytecode nesting too deep");
  auto c = std::make_shared<Chunk>();
  c->name = r.str();
  c->localCount = r.i32();
  uint32_t np = r.u32();
  for (uint32_t i = 0; i < np; i++) c->params.push_back(r.str());
  uint32_t ne = r.u32();
  for (uint32_t i = 0; i < ne; i++) c->exports.push_back(r.str());
  uint32_t nc = r.u32();
  for (uint32_t i = 0; i < nc; i++) {
    uint8_t t = r.u8();
    Value v;
    v.type = (Value::Type)t;
    if (t == Value::Bool) v.b = r.u8() != 0;
    else if (t == Value::Int) v.i = r.i64();
    else if (t == Value::Float) v.f = r.f64();
    else if (t == Value::Text) v.s = r.str();
    else if (t != Value::Null) fail("E_BYTECODE", "字节码常量类型无效", "invalid bytecode constant");
    c->constants.push_back(v);
  }
  uint32_t ni = r.u32();
  for (uint32_t i = 0; i < ni; i++) {
    Instr in; in.op = r.u8(); in.arg = r.i32(); in.arg2 = r.i32(); in.line = r.i32();
    c->code.push_back(in);
  }
  uint32_t nf = r.u32();
  for (uint32_t i = 0; i < nf; i++) c->functions.push_back(readChunk(r, depth + 1));
  return c;
}

}  // namespace

std::shared_ptr<Chunk> compile(const NodePtr& root, const std::string& name) {
  Compiler c;
  c.chunk->name = name;
  c.compileNode(root);
  c.emit(OP_NULL);
  c.emit(OP_RETURN);
  return c.chunk;
}
std::string serializeChunk(const Chunk& c) {
  Writer w;
  w.out += "AICB";
  w.u32(1);  // format version
  writeChunk(w, c);
  return w.out;
}
std::shared_ptr<Chunk> deserializeChunk(const std::string& bytes) {
  if (bytes.size() < 8 || bytes.compare(0, 4, "AICB") != 0)
    fail("E_BYTECODE", "不是有效的 .aicb 字节码文件", "not a valid .aicb bytecode file");
  Reader r{bytes.data() + 4, bytes.data() + bytes.size()};
  uint32_t ver = r.u32();
  if (ver != 1) fail("E_BYTECODE", "不支持的字节码版本", "unsupported bytecode version");
  return readChunk(r, 0);
}

}  // namespace aicl
