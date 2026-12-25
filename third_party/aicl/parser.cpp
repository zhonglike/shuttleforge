#include "aicl.hpp"
#include <map>
#include <set>

namespace aicl {
namespace {

struct Parser {
  const std::vector<Token>& t;
  std::string file;
  size_t pos = 0;
  std::set<std::string> customOps;
  Parser(const std::vector<Token>& toks, std::string f) : t(toks), file(std::move(f)) {}

  const Token& cur() const { return t[std::min(pos, t.size() - 1)]; }
  const Token& peek(size_t n = 1) const { return t[std::min(pos + n, t.size() - 1)]; }
  bool at(Tok k) const { return cur().kind == k; }
  Token take() { Token x = cur(); if (pos < t.size() - 1) pos++; return x; }
  bool eat(Tok k) { if (at(k)) { take(); return true; } return false; }
  [[noreturn]] void err(const std::string& zh, const std::string& en) {
    Error e("E_PARSE", zh, en, cur().line);
    e.file = file; e.col = cur().col; throw e;
  }
  Token expect(Tok k, const std::string& zh, const std::string& en) {
    if (!at(k)) err(zh, en);
    return take();
  }
  void skipSep() { while (at(Tok::Newline) || at(Tok::Semi)) take(); }
  void skipNewlines() { while (at(Tok::Newline)) take(); }

  NodePtr node(const std::string& kind, int line) {
    auto n = std::make_shared<Node>(); n->kind = kind; n->line = line; return n;
  }

  NodePtr parseProgram() {
    auto root = node("block", 1);
    skipSep();
    while (!at(Tok::End)) {
      root->kids.push_back(parseStatement());
      skipSep();
    }
    return root;
  }
  NodePtr parseBlock() {
    int ln = cur().line;
    expect(Tok::LBrace, "期望 {", "expected {");
    auto b = node("block", ln);
    skipSep();
    while (!at(Tok::RBrace) && !at(Tok::End)) {
      b->kids.push_back(parseStatement());
      skipSep();
    }
    expect(Tok::RBrace, "期望 }（代码块未闭合）", "expected } (unclosed block)");
    return b;
  }
  NodePtr parseBody() {  // block or single statement
    skipNewlines();
    if (at(Tok::LBrace)) return parseBlock();
    auto b = node("block", cur().line);
    b->kids.push_back(parseStatement());
    return b;
  }

  NodePtr parseStatement() {
    skipSep();
    Token tk = cur();
    // natural-language filler words
    if (at(Tok::Ident) && (tk.text == "就" || tk.text == "那么" || tk.text == "then")) {
      take(); return parseStatement();
    }
    bool exported = false;
    if (at(Tok::Export)) { take(); exported = true; tk = cur(); }

    switch (tk.kind) {
      case Tok::Print: {
        take();
        auto n = node("print", tk.line);
        if (!at(Tok::Newline) && !at(Tok::Semi) && !at(Tok::RBrace) && !at(Tok::End)) {
          n->kids.push_back(parseExpr());
          while (eat(Tok::Comma)) n->kids.push_back(parseExpr());
        }
        return n;
      }
      case Tok::Let: case Tok::Const: case Tok::IntKw: case Tok::FloatKw:
      case Tok::TextKw: case Tok::BoolKw: {
        take();
        int tag = tk.kind == Tok::IntKw ? 1 : tk.kind == Tok::FloatKw ? 2 :
                  tk.kind == Tok::TextKw ? 3 : tk.kind == Tok::BoolKw ? 4 :
                  tk.kind == Tok::Const ? 5 : 0;
        auto blk = node("block", tk.line);
        while (true) {
          std::string dname;
          if (at(Tok::Ident)) dname = take().text;
          else if (at(Tok::IntKw)) { take(); dname = "int"; }
          else if (at(Tok::FloatKw)) { take(); dname = "float"; }
          else if (at(Tok::TextKw)) { take(); dname = "text"; }
          else if (at(Tok::BoolKw)) { take(); dname = "bool"; }
          else err("声明需要变量名", "declaration needs a name");
          auto d = node("decl", tk.line);
          d->text = dname; d->i = tag;
          if (exported) d->names.push_back("export");
          if (eat(Tok::Eq)) d->kids.push_back(parseExpr());
          blk->kids.push_back(d);
          if (!eat(Tok::Comma)) break;
        }
        return blk->kids.size() == 1 ? blk->kids[0] : blk;
      }
      case Tok::If: {
        take();
        auto n = node("if", tk.line);
        n->kids.push_back(parseExpr());
        n->kids.push_back(parseBody());
        size_t save = pos;
        skipSep();
        if (at(Tok::Else)) {
          take();
          if (at(Tok::If)) {
            auto inner = node("block", cur().line);
            inner->kids.push_back(parseStatement());
            n->kids.push_back(inner);
          } else n->kids.push_back(parseBody());
        } else pos = save;
        return n;
      }
      case Tok::While: {
        take();
        auto n = node("while", tk.line);
        n->kids.push_back(parseExpr());
        n->kids.push_back(parseBody());
        return n;
      }
      case Tok::Parallel: {
        take();
        if (!at(Tok::For)) err("PARALLEL 后需要 FOR", "PARALLEL must be followed by FOR");
        auto n = parseFor(tk.line);
        n->i = 1;  // parallel flag
        return n;
      }
      case Tok::For: return parseFor(tk.line);
      case Tok::Break: take(); return node("break", tk.line);
      case Tok::Continue: take(); return node("continue", tk.line);
      case Tok::Function: {
        take();
        Token name = expect(Tok::Ident, "函数需要名字", "function needs a name");
        auto n = node("funcdecl", tk.line);
        n->text = name.text; n->i = exported ? 1 : 0;
        parseParams(n);
        skipNewlines();
        n->kids.push_back(parseBlock());
        return n;
      }
      case Tok::Return: {
        take();
        auto n = node("return", tk.line);
        if (!at(Tok::Newline) && !at(Tok::Semi) && !at(Tok::RBrace) && !at(Tok::End))
          n->kids.push_back(parseExpr());
        return n;
      }
      case Tok::Module: {
        take();
        Token name = expect(Tok::Ident, "模块需要名字", "module needs a name");
        auto n = node("module", tk.line);
        n->text = name.text;
        skipNewlines();
        n->kids.push_back(parseBlock());
        return n;
      }
      case Tok::Import: {
        take();
        auto n = node("import", tk.line);
        if (at(Tok::TextLit)) n->text = take().text;
        else if (at(Tok::Ident)) n->text = take().text;
        else err("IMPORT 需要路径字符串或模块名", "IMPORT needs a path string or module name");
        if (eat(Tok::As)) n->names.push_back(expect(Tok::Ident, "AS 后需要别名", "AS needs an alias").text);
        return n;
      }
      case Tok::Try: {
        take();
        auto n = node("try", tk.line);
        n->kids.push_back(parseBody());
        skipSep();
        expect(Tok::Catch, "TRY 后需要 CATCH", "TRY needs CATCH");
        if (eat(Tok::LParen)) {
          n->text = expect(Tok::Ident, "CATCH 需要变量名", "CATCH needs a variable").text;
          expect(Tok::RParen, "期望 )", "expected )");
        } else if (at(Tok::Ident)) n->text = take().text;
        n->kids.push_back(parseBody());
        return n;
      }
      case Tok::Throw: {
        take();
        auto n = node("throw", tk.line);
        n->kids.push_back(parseExpr());
        return n;
      }
      case Tok::Operator: {
        take();
        Token op = expect(Tok::TextLit, "OPERATOR 需要运算符字符串，如 OPERATOR \"%%\" (a, b) { }",
                          "OPERATOR needs an operator string, e.g. OPERATOR \"%%\" (a, b) { }");
        auto n = node("operatordecl", tk.line);
        n->text = op.text;
        parseParams(n);
        if (n->names.size() != 2)
          err("自定义运算符需要恰好 2 个参数", "custom operator needs exactly 2 parameters");
        skipNewlines();
        n->kids.push_back(parseBlock());
        customOps.insert(op.text);
        return n;
      }
      case Tok::Network: {
        // NETWORK ON / OFF as statement; GET etc. fall through to expression
        if (peek().kind == Tok::Ident) {
          std::string w = peek().text;
          std::string up;
          for (char c : w) up += (c >= 'a' && c <= 'z') ? char(c - 32) : c;
          if (up == "ON" || up == "OFF" || w == "开" || w == "关" || w == "开启" || w == "关闭") {
            take(); take();
            auto n = node("networkstmt", tk.line);
            n->text = (up == "ON" || w == "开" || w == "开启") ? "ON" : "OFF";
            return n;
          }
        }
        break;
      }
      case Tok::LBrace: return parseBlock();
      default: break;
    }
    if (exported) err("EXPORT 后需要声明或函数", "EXPORT must precede a declaration or function");
    // expression / assignment statement
    auto first = parseExpr();
    if (at(Tok::Eq) || at(Tok::PlusEq) || at(Tok::MinusEq) || at(Tok::StarEq) || at(Tok::SlashEq)) {
      Token op = take();
      auto n = node("assign", op.line);
      n->text = op.kind == Tok::Eq ? "" : op.kind == Tok::PlusEq ? "+" :
                op.kind == Tok::MinusEq ? "-" : op.kind == Tok::StarEq ? "*" : "/";
      n->kids.push_back(first);
      n->kids.push_back(parseExpr());
      return n;
    }
    auto n = node("exprstmt", first->line);
    n->kids.push_back(first);
    return n;
  }

  NodePtr parseFor(int ln) {
    expect(Tok::For, "期望 FOR", "expected FOR");
    Token var = expect(Tok::Ident, "FOR 需要循环变量", "FOR needs a loop variable");
    if (eat(Tok::In)) {
      auto n = node("forin", ln);
      n->text = var.text;
      n->kids.push_back(parseExpr());
      n->kids.push_back(parseBody());
      return n;
    }
    eat(Tok::From);
    auto n = node("forrange", ln);
    n->text = var.text;
    n->kids.push_back(parseExpr());
    if (!eat(Tok::To)) err("FOR 循环需要 TO，如 FOR i FROM 1 TO 10", "FOR loop needs TO, e.g. FOR i FROM 1 TO 10");
    n->kids.push_back(parseExpr());
    if (eat(Tok::Step)) n->kids.push_back(parseExpr());
    else { auto one = node("int", ln); one->i = 1; n->kids.push_back(one); }
    n->kids.push_back(parseBody());
    return n;
  }
  void parseParams(NodePtr n) {
    expect(Tok::LParen, "期望 (", "expected (");
    if (!at(Tok::RParen)) {
      while (true) {
        n->names.push_back(expect(Tok::Ident, "参数需要名字", "parameter needs a name").text);
        if (!eat(Tok::Comma)) break;
      }
    }
    expect(Tok::RParen, "期望 )", "expected )");
  }

  // ---- expressions ----
  static int precedence(const std::string& op) {
    if (op == "OR") return 1;
    if (op == "AND") return 2;
    if (op == "==" || op == "!=") return 3;
    if (op == "<" || op == "<=" || op == ">" || op == ">=") return 4;
    if (op.rfind("custom:", 0) == 0) return 5;
    if (op == "+" || op == "-") return 6;
    if (op == "*" || op == "/" || op == "%") return 7;
    if (op == "^") return 8;
    return -1;
  }
  std::optional<std::string> infixOp() {
    switch (cur().kind) {
      case Tok::Or: return "OR";
      case Tok::And: return "AND";
      case Tok::EqEq: return "==";
      case Tok::NotEq: return "!=";
      case Tok::Lt: return "<";
      case Tok::LtEq: return "<=";
      case Tok::Gt: return ">";
      case Tok::GtEq: return ">=";
      case Tok::Plus: return "+";
      case Tok::Minus: return "-";
      case Tok::Star: return "*";
      case Tok::Slash: return "/";
      case Tok::Percent: return "%";
      case Tok::Caret: return "^";
      case Tok::CustomOp: {
        std::string op = cur().text;
        if (op == "**" && !customOps.count(op)) return "^";
        if (customOps.count(op)) return "custom:" + op;
        return std::nullopt;
      }
      case Tok::Ident: {
        static const std::map<std::string, std::string> cmp = {
          {"大于", ">"}, {"小于", "<"}, {"等于", "=="}, {"不等于", "!="},
          {"大于等于", ">="}, {"小于等于", "<="}};
        auto it = cmp.find(cur().text);
        if (it != cmp.end()) return it->second;
        return std::nullopt;
      }
      default: return std::nullopt;
    }
  }
  NodePtr parseExpr(int minPrec = 1) {
    auto left = parseUnary();
    while (true) {
      if (at(Tok::Question) && minPrec <= 1) {
        int ln = take().line;
        auto n = node("ternary", ln);
        n->kids.push_back(left);
        n->kids.push_back(parseExpr());
        expect(Tok::Colon, "三元表达式需要 :", "ternary needs :");
        n->kids.push_back(parseExpr());
        left = n;
        continue;
      }
      auto op = infixOp();
      if (!op) break;
      int prec = precedence(*op);
      if (prec < minPrec) break;
      int ln = cur().line;
      take();
      skipNewlines();
      auto right = parseExpr(*op == "^" ? prec : prec + 1);
      auto n = node("binary", ln);
      n->text = *op;
      n->kids.push_back(left);
      n->kids.push_back(right);
      left = n;
    }
    return left;
  }
  NodePtr parseUnary() {
    Token tk = cur();
    if (at(Tok::Minus)) {
      take();
      auto n = node("unary", tk.line); n->text = "-";
      n->kids.push_back(parseUnary());
      return n;
    }
    if (at(Tok::Not)) {
      take();
      auto n = node("unary", tk.line); n->text = "NOT";
      n->kids.push_back(parseUnary());
      return n;
    }
    if (at(Tok::Plus)) { take(); return parseUnary(); }
    return parsePostfix();
  }
  NodePtr parsePostfix() {
    auto e = parsePrimary();
    while (true) {
      if (at(Tok::LParen)) {
        int ln = take().line;
        auto n = node("call", ln);
        n->kids.push_back(e);
        if (!at(Tok::RParen)) {
          while (true) {
            n->kids.push_back(parseExpr());
            if (!eat(Tok::Comma)) break;
          }
        }
        expect(Tok::RParen, "期望 )", "expected )");
        e = n;
      } else if (at(Tok::LBracket)) {
        int ln = take().line;
        auto n = node("index", ln);
        n->kids.push_back(e);
        n->kids.push_back(parseExpr());
        expect(Tok::RBracket, "期望 ]", "expected ]");
        e = n;
      } else if (at(Tok::Dot)) {
        int ln = take().line;
        Token name = expect(Tok::Ident, ". 后需要成员名", "member name expected after .");
        if (at(Tok::LParen)) {
          take();
          auto n = node("method", ln);
          n->text = name.text;
          n->kids.push_back(e);
          if (!at(Tok::RParen)) {
            while (true) {
              n->kids.push_back(parseExpr());
              if (!eat(Tok::Comma)) break;
            }
          }
          expect(Tok::RParen, "期望 )", "expected )");
          e = n;
        } else {
          auto n = node("member", ln);
          n->text = name.text;
          n->kids.push_back(e);
          e = n;
        }
      } else break;
    }
    return e;
  }
  NodePtr parsePrimary() {
    Token tk = cur();
    switch (tk.kind) {
      case Tok::IntLit: { take(); auto n = node("int", tk.line); n->i = tk.i; return n; }
      case Tok::FloatLit: { take(); auto n = node("float", tk.line); n->f = tk.f; return n; }
      case Tok::TextLit: { take(); auto n = node("text", tk.line); n->text = tk.text; return n; }
      case Tok::True: { take(); auto n = node("bool", tk.line); n->i = 1; return n; }
      case Tok::False: { take(); auto n = node("bool", tk.line); n->i = 0; return n; }
      case Tok::NullKw: take(); return node("null", tk.line);
      case Tok::IntKw: case Tok::FloatKw: case Tok::TextKw: case Tok::BoolKw: {
        // int(x)/float(x)/str(x)/bool(x) conversion calls; a bare type
        // word in expression position is a variable reference (LET text=..)
        take();
        std::string name = tk.kind == Tok::IntKw ? "int" :
                           tk.kind == Tok::FloatKw ? "float" :
                           tk.kind == Tok::TextKw ? "str" : "bool";
        auto n = node("var", tk.line);
        n->text = (name == "str" && !at(Tok::LParen)) ? "text" : name;
        return n;
      }
      case Tok::LParen: {
        take(); skipNewlines();
        auto e = parseExpr();
        skipNewlines();
        expect(Tok::RParen, "期望 )", "expected )");
        return e;
      }
      case Tok::LBracket: {
        take();
        auto n = node("array", tk.line);
        skipNewlines();
        if (!at(Tok::RBracket)) {
          while (true) {
            n->kids.push_back(parseExpr());
            skipNewlines();
            if (!eat(Tok::Comma)) break;
            skipNewlines();
          }
        }
        expect(Tok::RBracket, "期望 ]", "expected ]");
        return n;
      }
      case Tok::LBrace: {
        take();
        auto n = node("object", tk.line);
        skipNewlines();
        if (!at(Tok::RBrace)) {
          while (true) {
            std::string key;
            if (at(Tok::Ident)) key = take().text;
            else if (at(Tok::TextLit)) key = take().text;
            else err("对象键需要名字或字符串", "object key needs a name or string");
            expect(Tok::Colon, "对象需要 : 分隔键值", "object needs : between key and value");
            n->names.push_back(key);
            n->kids.push_back(parseExpr());
            skipNewlines();
            if (!eat(Tok::Comma)) break;
            skipNewlines();
          }
        }
        expect(Tok::RBrace, "期望 }", "expected }");
        return n;
      }
      case Tok::Function: {
        take();
        auto n = node("funcexpr", tk.line);
        if (at(Tok::Ident)) n->text = take().text;
        parseParams(n);
        skipNewlines();
        n->kids.push_back(parseBlock());
        return n;
      }
      case Tok::Ai: {
        take();
        auto n = node("ai", tk.line);
        n->text = tk.text;
        n->names = {"", ""};  // intensity, backend
        n->kids.push_back(parseExpr(3));
        parseAiModifiers(n);
        return n;
      }
      case Tok::Network: {
        take();
        Token w = expect(Tok::Ident, "NETWORK 后需要 GET/POST/DOWNLOAD/SEARCH/ON/OFF",
                         "NETWORK needs GET/POST/DOWNLOAD/SEARCH/ON/OFF");
        std::string up;
        for (char c : w.text) up += (c >= 'a' && c <= 'z') ? char(c - 32) : c;
        auto n = node("network", tk.line);
        n->text = up;
        if (up == "GET" || up == "SEARCH") n->kids.push_back(parseExpr(3));
        else if (up == "POST" || up == "DOWNLOAD") {
          n->kids.push_back(parseExpr(3));
          expect(Tok::Comma, "NETWORK " + up + " 需要两个参数", "NETWORK " + up + " needs two arguments");
          n->kids.push_back(parseExpr(3));
        } else err("未知 NETWORK 操作: " + w.text, "unknown NETWORK operation: " + w.text);
        return n;
      }
      case Tok::Ident: {
        static const std::map<std::string, std::string> aiZh = {
          {"问", "ASK"}, {"思考", "THINK"}, {"求解", "SOLVE"}, {"证明", "PROVE"},
          {"验证", "VERIFY"}, {"优化", "OPTIMIZE"}, {"发现", "DISCOVER"}, {"突破", "BREAKTHROUGH"}};
        auto ait = aiZh.find(tk.text);
        if (ait != aiZh.end() && peek().kind != Tok::LParen && peek().kind != Tok::Eq &&
            peek().kind != Tok::Dot && peek().kind != Tok::Newline) {
          take();
          auto n = node("ai", tk.line);
          n->text = ait->second;
          n->names = {"", ""};
          n->kids.push_back(parseExpr(3));
          parseAiModifiers(n);
          return n;
        }
        take();
        auto n = node("var", tk.line);
        n->text = tk.text;
        return n;
      }
      default:
        err("意外的符号，无法解析表达式", "unexpected token in expression");
    }
  }
  void parseAiModifiers(NodePtr n) {
    while (at(Tok::Ident)) {
      std::string w = cur().text;
      std::string up;
      for (char c : w) up += (c >= 'a' && c <= 'z') ? char(c - 32) : c;
      if (up == "INTENSITY" || w == "强度") {
        take();
        Token v = expect(Tok::Ident, "INTENSITY 后需要 LOW/MEDIUM/HIGH/ULTRA/MAX",
                         "INTENSITY needs LOW/MEDIUM/HIGH/ULTRA/MAX");
        std::string vu;
        for (char c : v.text) vu += (c >= 'a' && c <= 'z') ? char(c - 32) : c;
        static const std::map<std::string, std::string> zh = {
          {"低", "LOW"}, {"中", "MEDIUM"}, {"高", "HIGH"}, {"超", "ULTRA"}, {"极", "MAX"}};
        auto it = zh.find(v.text);
        n->names[0] = it != zh.end() ? it->second : vu;
      } else if (up == "BACKEND" || w == "后端") {
        take();
        Token v = expect(Tok::Ident, "BACKEND 后需要 API/LOCAL_O/LOCAL_L",
                         "BACKEND needs API/LOCAL_O/LOCAL_L");
        std::string vu;
        for (char c : v.text) vu += (c >= 'a' && c <= 'z') ? char(c - 32) : c;
        n->names[1] = vu;
      } else break;
    }
  }
};

void checkWalk(const NodePtr& n, const std::string& file, int funcDepth, int loopDepth,
               std::set<std::string>& consts, std::vector<Error>& out) {
  if (!n) return;
  auto add = [&](const std::string& zh, const std::string& en) {
    Error e("E_SEMANTIC", zh, en, n->line); e.file = file; out.push_back(e);
  };
  const std::string& k = n->kind;
  if (k == "return" && funcDepth == 0) add("RETURN 只能在函数内使用", "RETURN outside function");
  if ((k == "break" || k == "continue") && loopDepth == 0)
    add("BREAK/CONTINUE 只能在循环内使用", "BREAK/CONTINUE outside loop");
  if (k == "decl" && n->i == 5) consts.insert(n->text);
  if (k == "assign" && !n->kids.empty() && n->kids[0]->kind == "var" && consts.count(n->kids[0]->text))
    add("不能给常量 " + n->kids[0]->text + " 赋值", "cannot assign to constant " + n->kids[0]->text);
  if (k == "import") {
    std::string ext = extOf(n->text);
    if (!ext.empty() && ext != ".aijs" && ext != ".aicl" && ext != ".aicb" && ext != ".aiclib")
      add("只能导入 .aijs/.aicl/.aicb/.aiclib 模块: " + n->text,
          "can only import .aijs/.aicl/.aicb/.aiclib modules: " + n->text);
  }
  if (k == "ai") {
    static const std::set<std::string> levels = {"", "LOW", "MEDIUM", "HIGH", "ULTRA", "MAX"};
    static const std::set<std::string> backs = {"", "API", "LOCAL_O", "LOCAL_L"};
    if (n->names.size() > 0 && !levels.count(n->names[0]))
      add("未知推理强度: " + n->names[0], "unknown intensity: " + n->names[0]);
    if (n->names.size() > 1 && !backs.count(n->names[1]))
      add("未知 AI 后端: " + n->names[1], "unknown AI backend: " + n->names[1]);
  }
  int fd = funcDepth + (k == "funcdecl" || k == "funcexpr" || k == "operatordecl" ? 1 : 0);
  int ld = loopDepth + (k == "while" || k == "forrange" || k == "forin" ? 1 : 0);
  if (k == "funcdecl" || k == "funcexpr" || k == "operatordecl") ld = 0;
  for (auto& c : n->kids) checkWalk(c, file, fd, ld, consts, out);
}

}  // namespace

NodePtr parse(const std::vector<Token>& toks, const std::string& file) {
  Parser p(toks, file);
  return p.parseProgram();
}
std::vector<Error> semanticCheck(const NodePtr& root, const std::string& file) {
  std::vector<Error> out;
  std::set<std::string> consts;
  checkWalk(root, file, 0, 0, consts, out);
  return out;
}

}  // namespace aicl
