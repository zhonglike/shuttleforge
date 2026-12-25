#include "aicl.hpp"
#include <map>

namespace aicl {

// ---- natural-language line preprocessing ----
// Lines beginning with 计算 / 求值 / calculate become PRINT (<expr>),
// with Chinese numerals and 加减乘除 translated. Lines beginning with
// "= " are direct formula input (SPEC §3.2). Everything else is untouched.
static std::string chineseNumberToDigits(const std::string& s, size_t& pos);
static bool startsWithAt(const std::string& s, size_t pos, const char* w) {
size_t n = std::strlen(w);
return s.compare(pos, n, w) == 0;
}
// Parse a Chinese numeral run starting at pos (UTF-8). Returns digit text or "".
static std::string chineseNumberToDigits(const std::string& s, size_t& pos) {
static const std::map<std::string, int> digit = {
{"零",0},{"一",1},{"二",2},{"两",2},{"三",3},{"四",4},{"五",5},
{"六",6},{"七",7},{"八",8},{"九",9}};
static const std::map<std::string, int> unit = {{"十",10},{"百",100},{"千",1000},{"万",10000}};
auto peekChar = [&](size_t p) -> std::string {
if (p >= s.size()) return "";
unsigned char c = s[p];
size_t n = c < 0x80? 1: c < 0xE0? 2: c < 0xF0? 3: 4;
return s.substr(p, std::min(n, s.size() - p));
};
long long total = 0, section = 0; int lastDigit = -1; bool any = false; bool decimal = false;
std::string frac;
size_t p = pos;
while (p < s.size()) {
std::string ch = peekChar(p);
if (decimal) {
auto it = digit.find(ch);
if (it == digit.end()) break;
frac += char('0' + it->second); p += ch.size(); continue;
}
if (ch == "点") { decimal = true; p += ch.size(); continue;}
auto dit = digit.find(ch);
if (dit!= digit.end()) { lastDigit = dit->second; any = true; p += ch.size(); continue;}
auto uit = unit.find(ch);
if (uit!= unit.end()) {
any = true;
int u = uit->second;
if (u == 10000) { section = (section + (lastDigit < 0? 0: lastDigit)) * u; total += section; section = 0;}
else section += (lastDigit < 0? 1: lastDigit) * u;
lastDigit = -1; p += ch.size(); continue;
}
break;
}
if (!any) return "";
long long value = total + section + (lastDigit < 0? 0: lastDigit);
pos = p;
std::string out = std::to_string(value);
if (decimal) out += "." + (frac.empty()? "0": frac);
return out;
}

static std::string translateNaturalExpr(const std::string& expr) {
std::string out;
size_t i = 0;
while (i < expr.size()) {
if (startsWithAt(expr, i, "乘以")) { out += "*"; i += 6; continue;}
if (startsWithAt(expr, i, "除以")) { out += "/"; i += 6; continue;}
if (startsWithAt(expr, i, "的平方")) { out += "^2"; i += 9; continue;}
if (startsWithAt(expr, i, "加")) { out += "+"; i += 3; continue;}
if (startsWithAt(expr, i, "减")) { out += "-"; i += 3; continue;}
if (startsWithAt(expr, i, "乘")) { out += "*"; i += 3; continue;}
if (startsWithAt(expr, i, "除")) { out += "/"; i += 3; continue;}
if (startsWithAt(expr, i, "等于")) { out += "=="; i += 6; continue;}
if (startsWithAt(expr, i, "大于")) { out += ">"; i += 6; continue;}
if (startsWithAt(expr, i, "小于")) { out += "<"; i += 6; continue;}
size_t save = i;
std::string num = chineseNumberToDigits(expr, i);
if (!num.empty()) { out += num; continue;}
i = save;
// copy one UTF-8 char
unsigned char c = expr[i];
size_t n = c < 0x80? 1: c < 0xE0? 2: c < 0xF0? 3: 4;
out += expr.substr(i, std::min(n, expr.size() - i));
i += n;
}
return out;
}


// AIAPI((url), key, intensity) / think((max)) line forms (bare, unquoted args)
static std::string normalizeFullwidth(std::string s) {
  auto rep = [&](const char* from, const char* to) {
    size_t p = 0; std::string f = from;
    while ((p = s.find(f, p)) != std::string::npos) { s.replace(p, f.size(), to); p += std::strlen(to); }
  };
  rep("（", "("); rep("）", ")"); rep("，", ",");
  return s;
}
static std::string quoteArg(std::string a) {
  a = trim(a);
  while (a.size() >= 2 && a.front() == '(' && a.back() == ')') a = trim(a.substr(1, a.size() - 2));
  if (a.size() >= 2 && (a.front() == '"' || a.front() == '\'') && a.back() == a.front())
    a = a.substr(1, a.size() - 2);
  std::string out = "\"";
  for (char c : a) { if (c == '"' || c == '\\') out += '\\'; out += c; }
  return out + "\"";
}
static std::optional<std::string> transformAiConfigLine(const std::string& tIn) {
  std::string t = normalizeFullwidth(tIn);
  auto splitArgs = [](const std::string& inner) {
    std::vector<std::string> args; std::string cur; int depth = 0; bool inStr = false;
    for (char c : inner) {
      if (c == '"') inStr = !inStr;
      if (!inStr && c == '(') depth++;
      if (!inStr && c == ')') depth--;
      if (!inStr && c == ',' && depth == 0) { args.push_back(cur); cur.clear(); continue; }
      cur += c;
    }
    if (!trim(cur).empty() || !args.empty()) args.push_back(cur);
    return args;
  };
  if (t.rfind("AIAPI", 0) == 0 || t.rfind("aiapi", 0) == 0) {
    size_t open = t.find('('), close = t.rfind(')');
    if (open == std::string::npos || close == std::string::npos || close <= open) return std::nullopt;
    auto args = splitArgs(t.substr(open + 1, close - open - 1));
    std::string out = "PRINT aiapi(";
    for (size_t i = 0; i < args.size(); i++) { if (i) out += ", "; out += quoteArg(args[i]); }
    return out + ")";
  }
  if ((t.rfind("think", 0) == 0 && t.size() > 5 && (t[5] == '(' || t[5] == ' '))) {
    std::string rest = trim(t.substr(5));
    while (rest.size() >= 2 && rest.front() == '(' && rest.back() == ')')
      rest = trim(rest.substr(1, rest.size() - 2));
    std::string lv;
    for (char c : rest) if (std::isalpha((unsigned char)c)) lv += c;
    std::string up = lv;
    for (auto& c : up) if (c >= 'a' && c <= 'z') c -= 32;
    if (up == "LOW" || up == "MEDIUM" || up == "HIGH" || up == "ULTRA" || up == "MAX")
      return std::string("PRINT think_level(") + quoteArg(lv) + ")";
  }
  return std::nullopt;
}

std::string preprocessNatural(const std::string& source) {
std::string out;
size_t i = 0;
while (i <= source.size()) {
size_t nl = source.find('\n', i);
std::string line = source.substr(i, nl == std::string::npos? std::string::npos: nl - i);
std::string t = trim(line);
std::string replaced;
auto stripPrefix = [&](const char* w) -> std::optional<std::string> {
if (t.rfind(w, 0) == 0) return trim(t.substr(std::strlen(w)));
return std::nullopt;
};
if (auto e = transformAiConfigLine(t)) replaced = *e;
else if (auto e = stripPrefix("计算")) replaced = "PRINT (" + translateNaturalExpr(*e) + ")";
else if (auto e = stripPrefix("求值")) replaced = "PRINT (" + translateNaturalExpr(*e) + ")";
else if (auto e = stripPrefix("calculate ")) replaced = "PRINT (" + *e + ")";
else if (auto e = stripPrefix("Calculate ")) replaced = "PRINT (" + *e + ")";
else if (t.size() > 2 && t[0] == '=' && t[1] == ' ')
replaced = "PRINT (" + translateNaturalExpr(trim(t.substr(2))) + ")";
out += replaced.empty()? line: replaced;
if (nl == std::string::npos) break;
out += "\n";
i = nl + 1;
}
return out;
}

// ---- lexer ----
static const std::map<std::string, Tok>& keywords() {
static std::map<std::string, Tok> kw = {
{"PRINT", Tok::Print}, {"打印", Tok::Print}, {"显示", Tok::Print}, {"输出", Tok::Print},
{"LET", Tok::Let}, {"变量", Tok::Let}, {"VAR", Tok::Let},
{"CONST", Tok::Const}, {"常量", Tok::Const},
{"INT", Tok::IntKw}, {"整数", Tok::IntKw},
{"FLOAT", Tok::FloatKw}, {"小数", Tok::FloatKw},
{"TEXT", Tok::TextKw}, {"文本", Tok::TextKw},
{"BOOL", Tok::BoolKw}, {"布尔", Tok::BoolKw},
{"IF", Tok::If}, {"如果", Tok::If},
{"ELSE", Tok::Else}, {"否则", Tok::Else},
{"WHILE", Tok::While}, {"当", Tok::While},
{"FOR", Tok::For}, {"对于", Tok::For},
{"FROM", Tok::From}, {"从", Tok::From},
{"TO", Tok::To}, {"到", Tok::To},
{"STEP", Tok::Step}, {"步长", Tok::Step},
{"IN", Tok::In}, {"在", Tok::In},
{"BREAK", Tok::Break}, {"跳出", Tok::Break},
{"CONTINUE", Tok::Continue}, {"继续", Tok::Continue},
{"FUNCTION", Tok::Function}, {"函数", Tok::Function}, {"FUNC", Tok::Function},
{"RETURN", Tok::Return}, {"返回", Tok::Return},
{"MODULE", Tok::Module}, {"模块", Tok::Module},
{"IMPORT", Tok::Import}, {"导入", Tok::Import},
{"EXPORT", Tok::Export}, {"导出", Tok::Export},
{"AS", Tok::As}, {"作为", Tok::As},
{"TRY", Tok::Try}, {"尝试", Tok::Try},
{"CATCH", Tok::Catch}, {"捕获", Tok::Catch},
{"THROW", Tok::Throw}, {"抛出", Tok::Throw},
{"TRUE", Tok::True}, {"真", Tok::True},
{"FALSE", Tok::False}, {"假", Tok::False},
{"NULL", Tok::NullKw}, {"空", Tok::NullKw},
{"AND", Tok::And}, {"且", Tok::And},
{"OR", Tok::Or}, {"或", Tok::Or},
{"NOT", Tok::Not}, {"非", Tok::Not},
{"OPERATOR", Tok::Operator}, {"运算符", Tok::Operator},
{"PARALLEL", Tok::Parallel}, {"并行", Tok::Parallel},
{"NETWORK", Tok::Network}, {"网络", Tok::Network},
};
return kw;
}
static bool isAiWord(const std::string& up) {
static const char* words[] = {"THINK","ASK","SOLVE","PROVE","VERIFY","OPTIMIZE","DISCOVER","BREAKTHROUGH"};
for (auto w: words) if (up == w) return true;
return false;
}
static std::string upperAscii(std::string s) {
for (auto& c: s) if (c >= 'a' && c <= 'z') c -= 32;
return s;
}

std::vector<Token> lex(const std::string& sourceIn, const std::string& file) {
std::string src = preprocessNatural(sourceIn);
// strip UTF-8 BOM
if (src.size() >= 3 && (unsigned char)src[0] == 0xEF && (unsigned char)src[1] == 0xBB && (unsigned char)src[2] == 0xBF)
src = src.substr(3);
std::vector<Token> out;
size_t i = 0; int line = 1, col = 1;
auto peek = [&](size_t off = 0) -> char { return i + off < src.size()? src[i + off]: '\0';};
auto adv = [&](size_t n = 1) {
for (size_t k = 0; k < n && i < src.size(); k++, i++) {
if (src[i] == '\n') { line++; col = 1;} else col++;
}
};
auto push = [&](Tok k, std::string text = "", int ln = -1, int cl = -1) {
Token t; t.kind = k; t.text = std::move(text);
t.line = ln < 0? line: ln; t.col = cl < 0? col: cl;
out.push_back(std::move(t));
};
while (i < src.size()) {
char c = peek();
int startLine = line, startCol = col;
if (c == ' ' || c == '\t' || c == '\r') { adv(); continue;}
if (c == '\n') { push(Tok::Newline, "", startLine, startCol); adv(); continue;}
if (c == '#') { while (i < src.size() && peek()!= '\n') adv(); continue;}
if (c == '/' && peek(1) == '/') { while (i < src.size() && peek()!= '\n') adv(); continue;}
if (c == '/' && peek(1) == '*') {
adv(2);
while (i < src.size() &&!(peek() == '*' && peek(1) == '/')) adv();
if (i < src.size()) adv(2);
continue;
}
// Chinese punctuation as ASCII equivalents
if ((unsigned char)c >= 0x80) {
std::string ch = src.substr(i, std::min<size_t>(3, src.size() - i));
static const std::map<std::string, Tok> punct = {
{"；", Tok::Semi}, {"，", Tok::Comma}, {"（", Tok::LParen}, {"）", Tok::RParen},
{"：", Tok::Colon}, {"。", Tok::Newline}, {"", Tok::RBracket},
};
auto it = punct.find(ch);
if (it!= punct.end()) { push(it->second, "", startLine, startCol); adv(3); continue;}
// identifier: run of non-ASCII (except punctuation) + ASCII ident chars
std::string id;
while (i < src.size()) {
unsigned char u = src[i];
if (u >= 0x80) {
std::string ch3 = src.substr(i, std::min<size_t>(3, src.size() - i));
if (punct.count(ch3)) break;
size_t n = u < 0xE0? 2: u < 0xF0? 3: 4;
id += src.substr(i, std::min(n, src.size() - i)); adv(n);
} else if (std::isalnum(u) || u == '_') { id += src[i]; adv();}
else break;
}
auto kit = keywords().find(id);
if (kit!= keywords().end()) push(kit->second, id, startLine, startCol);
else push(Tok::Ident, id, startLine, startCol);
continue;
}
if (std::isalpha((unsigned char)c) || c == '_') {
std::string id;
while (i < src.size() && (std::isalnum((unsigned char)peek()) || peek() == '_')) { id += peek(); adv();}
// identifier may continue with CJK
while (i < src.size() && (unsigned char)peek() >= 0x80) {
unsigned char u = src[i];
size_t n = u < 0xE0? 2: u < 0xF0? 3: 4;
id += src.substr(i, std::min(n, src.size() - i)); adv(n);
}
std::string up = upperAscii(id);
auto kit = keywords().find(up);
if (kit!= keywords().end()) push(kit->second, id, startLine, startCol);
else if (isAiWord(up)) push(Tok::Ai, up, startLine, startCol);
else push(Tok::Ident, id, startLine, startCol);
continue;
}
if (std::isdigit((unsigned char)c) || (c == '.' && std::isdigit((unsigned char)peek(1)))) {
std::string num; bool isFloat = false;
if (c == '0' && (peek(1) == 'x' || peek(1) == 'X')) {
adv(2);
while (std::isxdigit((unsigned char)peek())) { num += peek(); adv();}
Token t; t.kind = Tok::IntLit; t.line = startLine; t.col = startCol;
t.i = num.empty()? 0: std::stoll(num, nullptr, 16);
out.push_back(t); continue;
}
while (std::isdigit((unsigned char)peek())) { num += peek(); adv();}
if (peek() == '.' && std::isdigit((unsigned char)peek(1))) {
isFloat = true; num += '.'; adv();
while (std::isdigit((unsigned char)peek())) { num += peek(); adv();}
}
if (peek() == 'e' || peek() == 'E') {
size_t save = i; std::string exp; exp += peek(); adv();
if (peek() == '+' || peek() == '-') { exp += peek(); adv();}
if (std::isdigit((unsigned char)peek())) {
isFloat = true; num += exp;
while (std::isdigit((unsigned char)peek())) { num += peek(); adv();}
} else { i = save;}
}
Token t; t.line = startLine; t.col = startCol;
if (isFloat) { t.kind = Tok::FloatLit; t.f = std::stod(num);}
else { t.kind = Tok::IntLit; t.i = std::stoll(num);}
out.push_back(t); continue;
}
if (c == '"' || c == '\'') {
char quote = c; adv();
std::string s;
while (i < src.size() && peek()!= quote) {
if (peek() == '\n') {
Error e("E_LEX", "字符串未闭合", "unterminated string", startLine);
e.file = file; e.col = startCol; throw e;
}
if (peek() == '\\' && i + 1 < src.size()) {
adv(); char e = peek(); adv();
switch (e) {
case 'n': s += '\n'; break; case 't': s += '\t'; break;
case 'r': s += '\r'; break; case '\\': s += '\\'; break;
case '"': s += '"'; break; case '\'': s += '\''; break;
case '0': s += '\0'; break;
case 'u': {
std::string hex;
for (int k = 0; k < 4 && std::isxdigit((unsigned char)peek()); k++) { hex += peek(); adv();}
unsigned cp = hex.empty()? 0: (unsigned)std::stoul(hex, nullptr, 16);
if (cp < 0x80) s += (char)cp;
else if (cp < 0x800) { s += (char)(0xC0 | (cp >> 6)); s += (char)(0x80 | (cp & 63));}
else { s += (char)(0xE0 | (cp >> 12)); s += (char)(0x80 | ((cp >> 6) & 63)); s += (char)(0x80 | (cp & 63));}
break;
}
default: s += e; break;
}
} else { s += peek(); adv();}
}
if (i >= src.size()) {
Error e("E_LEX", "字符串未闭合", "unterminated string", startLine);
e.file = file; e.col = startCol; throw e;
}
adv(); // closing quote
push(Tok::TextLit, s, startLine, startCol);
continue;
}
// operators / punctuation
std::string three = src.substr(i, std::min<size_t>(3, src.size() - i));
if (three == "<=>") { push(Tok::CustomOp, three, startLine, startCol); adv(3); continue; }
std::string two = src.substr(i, std::min<size_t>(2, src.size() - i));
if (two == "**" || two == "%%" || two == "<>") { push(Tok::CustomOp, two, startLine, startCol); adv(2); continue; }
static const std::map<std::string, Tok> twoOps = {
{"==", Tok::EqEq}, {"!=", Tok::NotEq}, {"<=", Tok::LtEq}, {">=", Tok::GtEq},
{"+=", Tok::PlusEq}, {"-=", Tok::MinusEq}, {"*=", Tok::StarEq}, {"/=", Tok::SlashEq},
{"&&", Tok::And}, {"||", Tok::Or},
};
auto tit = twoOps.find(two);
if (tit!= twoOps.end()) { push(tit->second, two, startLine, startCol); adv(2); continue;}
switch (c) {
case '+': push(Tok::Plus, "+", startLine, startCol); adv(); continue;
case '-': push(Tok::Minus, "-", startLine, startCol); adv(); continue;
case '*': push(Tok::Star, "*", startLine, startCol); adv(); continue;
case '/': push(Tok::Slash, "/", startLine, startCol); adv(); continue;
case '%': push(Tok::Percent, "%", startLine, startCol); adv(); continue;
case '^': push(Tok::Caret, "^", startLine, startCol); adv(); continue;
case '=': push(Tok::Eq, "=", startLine, startCol); adv(); continue;
case '<': push(Tok::Lt, "<", startLine, startCol); adv(); continue;
case '>': push(Tok::Gt, ">", startLine, startCol); adv(); continue;
case '!': push(Tok::Not, "!", startLine, startCol); adv(); continue;
case '(': push(Tok::LParen, "(", startLine, startCol); adv(); continue;
case ')': push(Tok::RParen, ")", startLine, startCol); adv(); continue;
case '{': push(Tok::LBrace, "{", startLine, startCol); adv(); continue;
case '}': push(Tok::RBrace, "}", startLine, startCol); adv(); continue;
case '[': push(Tok::LBracket, "[", startLine, startCol); adv(); continue;
case ']': push(Tok::RBracket, "]", startLine, startCol); adv(); continue;
case ',': push(Tok::Comma, ",", startLine, startCol); adv(); continue;
case ';': push(Tok::Semi, ";", startLine, startCol); adv(); continue;
case ':': push(Tok::Colon, ":", startLine, startCol); adv(); continue;
case '.': push(Tok::Dot, ".", startLine, startCol); adv(); continue;
case '?': push(Tok::Question, "?", startLine, startCol); adv(); continue;
default: break;
}
// custom operator symbol run (e.g. %% <=> ** @#)
if (std::strchr("~@$&|\\", c) || c == '%' || c == '*') {
std::string op;
while (i < src.size() && std::strchr("~@$&|\\%*<>!=+-/^", peek())) { op += peek(); adv();}
push(Tok::CustomOp, op, startLine, startCol);
continue;
}
Error e("E_LEX", std::string("无法识别的字符: ") + c,
std::string("unexpected character: ") + c, startLine);
e.file = file; e.col = startCol; throw e;
}
push(Tok::End, "", line, col);
return out;
}

} // namespace aicl
