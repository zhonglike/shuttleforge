#include "aicl.hpp"
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <random>
#include <thread>
#include <iostream>
#include <algorithm>
#include <functional>
#include <ctime>

namespace aicl {
namespace {

using Args = std::vector<Value>;
void needArgs(const Args& a, size_t lo, size_t hi, const char* name, int line) {
  if (a.size() < lo || a.size() > hi)
    fail("E_ARITY", std::string(name) + " 参数个数不对", std::string(name) + " wrong argument count", line);
}
double num(const Value& v, const char* name, int line) {
  if (!v.isNumber())
    fail("E_TYPE", std::string(name) + " 需要数字，得到 " + v.typeName(),
         std::string(name) + " needs a number, got " + v.typeName(), line);
  return v.asDouble();
}
std::string text(const Value& v) { return v.display(); }
std::mt19937_64& rng() {
  static thread_local std::mt19937_64 r(
      (uint64_t)std::chrono::steady_clock::now().time_since_epoch().count());
  return r;
}
std::vector<std::string> utf8Chars(const std::string& s) {
  std::vector<std::string> out;
  size_t i = 0;
  while (i < s.size()) {
    unsigned char c = s[i];
    size_t n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
    n = std::min(n, s.size() - i);
    out.push_back(s.substr(i, n));
    i += n;
  }
  return out;
}
Value numResult(double d) {
  if (d == std::floor(d) && std::fabs(d) < 9e15 && std::isfinite(d))
    return Value::integer((int64_t)d);
  return Value::real(d);
}

// ---- chemistry ----
const std::map<std::string, double>& elementMass() {
  static std::map<std::string, double> m = {
    {"H",1.008},{"He",4.003},{"Li",6.94},{"Be",9.012},{"B",10.81},{"C",12.011},
    {"N",14.007},{"O",15.999},{"F",18.998},{"Ne",20.180},{"Na",22.990},{"Mg",24.305},
    {"Al",26.982},{"Si",28.085},{"P",30.974},{"S",32.06},{"Cl",35.45},{"Ar",39.948},
    {"K",39.098},{"Ca",40.078},{"Fe",55.845},{"Cu",63.546},{"Zn",65.38},{"Br",79.904},
    {"Ag",107.87},{"I",126.90},{"Ba",137.33},{"Au",196.97},{"Hg",200.59},{"Pb",207.2},
  };
  return m;
}
// parse formula into element counts; supports parentheses
std::map<std::string, double> parseFormula(const std::string& s, size_t& pos, int line) {
  std::map<std::string, double> counts;
  while (pos < s.size() && s[pos] != ')') {
    if (s[pos] == '(') {
      pos++;
      auto inner = parseFormula(s, pos, line);
      if (pos >= s.size() || s[pos] != ')')
        fail("E_CHEM", "化学式括号未闭合: " + s, "unbalanced parentheses in formula: " + s, line);
      pos++;
      double mult = 0;
      while (pos < s.size() && std::isdigit((unsigned char)s[pos]))
        mult = mult * 10 + (s[pos++] - '0');
      if (mult == 0) mult = 1;
      for (auto& kv : inner) counts[kv.first] += kv.second * mult;
    } else if (std::isupper((unsigned char)s[pos])) {
      std::string el(1, s[pos++]);
      if (pos < s.size() && std::islower((unsigned char)s[pos])) el += s[pos++];
      double n = 0;
      while (pos < s.size() && std::isdigit((unsigned char)s[pos]))
        n = n * 10 + (s[pos++] - '0');
      counts[el] += n == 0 ? 1 : n;
    } else if (s[pos] == ' ' || s[pos] == '.') pos++;
    else fail("E_CHEM", "无法解析化学式: " + s, "cannot parse formula: " + s, line);
  }
  return counts;
}
std::vector<std::string> splitTrim(const std::string& s, char delim) {
  std::vector<std::string> out;
  size_t i = 0;
  while (i <= s.size()) {
    size_t p = s.find(delim, i);
    std::string part = trim(s.substr(i, p == std::string::npos ? std::string::npos : p - i));
    if (!part.empty()) out.push_back(part);
    if (p == std::string::npos) break;
    i = p + 1;
  }
  return out;
}
std::string stripCoeff(const std::string& term, double& coeff) {
  size_t i = 0;
  while (i < term.size() && (std::isdigit((unsigned char)term[i]) || term[i] == '.')) i++;
  coeff = i ? std::stod(term.substr(0, i)) : 1;
  return trim(term.substr(i));
}

}  // namespace

void installStdlib(GlobalsPtr g) {
  auto reg = [&](const std::string& name,
                 std::function<Value(const Args&, int)> fn) {
    auto b = std::make_shared<BuiltinFn>();
    b->name = name; b->fn = std::move(fn);
    g->vars[name] = Value::builtinFn(b);
  };
  g->vars["PI"] = Value::real(3.141592653589793);
  g->vars["E"] = Value::real(2.718281828459045);
  g->vars["SPEED_OF_LIGHT"] = Value::real(299792458.0);
  g->vars["GRAVITY"] = Value::real(9.80665);
  g->vars["PLANCK"] = Value::real(6.62607015e-34);
  g->vars["BOLTZMANN"] = Value::real(1.380649e-23);
  g->vars["AVOGADRO"] = Value::real(6.02214076e23);

  reg("print", [](const Args& a, int) {
    std::string line;
    for (size_t i = 0; i < a.size(); i++) { if (i) line += " "; line += a[i].display(); }
    line += "\n";
    std::fwrite(line.data(), 1, line.size(), stdout);
    std::fflush(stdout);
    return Value::null();
  });
  reg("len", [](const Args& a, int line) {
    needArgs(a, 1, 1, "len", line);
    if (a[0].type == Value::Array) return Value::integer((int64_t)a[0].arr->size());
    if (a[0].type == Value::Text) return Value::integer((int64_t)utf8Chars(a[0].s).size());
    if (a[0].type == Value::Object) return Value::integer((int64_t)a[0].obj->size());
    fail("E_TYPE", "len 需要数组/文本/对象", "len needs ARRAY/TEXT/OBJECT", line);
  });
  reg("type", [](const Args& a, int line) {
    needArgs(a, 1, 1, "type", line);
    return Value::text(a[0].typeName());
  });
  reg("str", [](const Args& a, int line) {
    needArgs(a, 1, 1, "str", line);
    return Value::text(a[0].display());
  });
  reg("int", [](const Args& a, int line) {
    needArgs(a, 1, 1, "int", line);
    if (a[0].type == Value::Int) return a[0];
    if (a[0].type == Value::Float) return Value::integer((int64_t)a[0].f);
    if (a[0].type == Value::Bool) return Value::integer(a[0].b ? 1 : 0);
    if (a[0].type == Value::Text) {
      try { return Value::integer(std::stoll(trim(a[0].s))); } catch (...) {}
    }
    fail("E_TYPE", "无法转换为 INT: " + a[0].display(), "cannot convert to INT: " + a[0].display(), line);
  });
  reg("float", [](const Args& a, int line) {
    needArgs(a, 1, 1, "float", line);
    if (a[0].isNumber()) return Value::real(a[0].asDouble());
    if (a[0].type == Value::Text) {
      try { return Value::real(std::stod(trim(a[0].s))); } catch (...) {}
    }
    fail("E_TYPE", "无法转换为 FLOAT: " + a[0].display(), "cannot convert to FLOAT", line);
  });
  reg("bool", [](const Args& a, int line) {
    needArgs(a, 1, 1, "bool", line);
    return Value::boolean(a[0].truthy());
  });
  reg("input", [](const Args& a, int) {
    if (!a.empty()) { std::fputs(a[0].display().c_str(), stdout); std::fflush(stdout); }
    std::string line;
    if (!std::getline(std::cin, line)) return Value::text("");
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return Value::text(line);
  });
  reg("range", [](const Args& a, int line) {
    needArgs(a, 1, 3, "range", line);
    double start = a.size() == 1 ? 0 : num(a[0], "range", line);
    double end = a.size() == 1 ? num(a[0], "range", line) : num(a[1], "range", line);
    double step = a.size() == 3 ? num(a[2], "range", line) : 1;
    if (step == 0) fail("E_MATH", "range 步长不能为零", "range step cannot be zero", line);
    auto arr = std::make_shared<std::vector<Value>>();
    for (double x = start; step > 0 ? x < end : x > end; x += step) {
      arr->push_back(numResult(x));
      if (arr->size() > 10000000) fail("E_LIMIT", "range 过大", "range too large", line);
    }
    return Value::array(arr);
  });
  reg("push", [](const Args& a, int line) {
    needArgs(a, 2, 2, "push", line);
    if (a[0].type != Value::Array) fail("E_TYPE", "push 需要数组", "push needs ARRAY", line);
    a[0].arr->push_back(a[1]);
    return a[0];
  });
  reg("pop", [](const Args& a, int line) {
    needArgs(a, 1, 1, "pop", line);
    if (a[0].type != Value::Array || a[0].arr->empty())
      fail("E_TYPE", "pop 需要非空数组", "pop needs non-empty ARRAY", line);
    Value v = a[0].arr->back(); a[0].arr->pop_back();
    return v;
  });
  reg("sort", [](const Args& a, int line) {
    needArgs(a, 1, 1, "sort", line);
    if (a[0].type != Value::Array) fail("E_TYPE", "sort 需要数组", "sort needs ARRAY", line);
    auto arr = std::make_shared<std::vector<Value>>(*a[0].arr);
    std::sort(arr->begin(), arr->end(), [](const Value& x, const Value& y) {
      if (x.isNumber() && y.isNumber()) return x.asDouble() < y.asDouble();
      return x.display() < y.display();
    });
    return Value::array(arr);
  });
  reg("reverse", [](const Args& a, int line) {
    needArgs(a, 1, 1, "reverse", line);
    if (a[0].type == Value::Array) {
      auto arr = std::make_shared<std::vector<Value>>(a[0].arr->rbegin(), a[0].arr->rend());
      return Value::array(arr);
    }
    if (a[0].type == Value::Text) {
      auto chars = utf8Chars(a[0].s);
      std::string r;
      for (auto it = chars.rbegin(); it != chars.rend(); ++it) r += *it;
      return Value::text(r);
    }
    fail("E_TYPE", "reverse 需要数组或文本", "reverse needs ARRAY or TEXT", line);
  });
  reg("keys", [](const Args& a, int line) {
    needArgs(a, 1, 1, "keys", line);
    if (a[0].type != Value::Object) fail("E_TYPE", "keys 需要对象", "keys needs OBJECT", line);
    auto arr = std::make_shared<std::vector<Value>>();
    for (auto& kv : *a[0].obj) arr->push_back(Value::text(kv.first));
    return Value::array(arr);
  });
  reg("values", [](const Args& a, int line) {
    needArgs(a, 1, 1, "values", line);
    if (a[0].type != Value::Object) fail("E_TYPE", "values 需要对象", "values needs OBJECT", line);
    auto arr = std::make_shared<std::vector<Value>>();
    for (auto& kv : *a[0].obj) arr->push_back(kv.second);
    return Value::array(arr);
  });
  reg("contains", [](const Args& a, int line) {
    needArgs(a, 2, 2, "contains", line);
    if (a[0].type == Value::Text) return Value::boolean(a[0].s.find(text(a[1])) != std::string::npos);
    if (a[0].type == Value::Array) {
      for (auto& v : *a[0].arr) if (v.display() == a[1].display() && v.type == a[1].type)
        return Value::boolean(true);
      return Value::boolean(false);
    }
    if (a[0].type == Value::Object) return Value::boolean(objFind(a[0].obj, text(a[1])) != nullptr);
    fail("E_TYPE", "contains 需要文本/数组/对象", "contains needs TEXT/ARRAY/OBJECT", line);
  });
  reg("upper", [](const Args& a, int line) {
    needArgs(a, 1, 1, "upper", line);
    std::string s = text(a[0]);
    for (auto& c : s) if (c >= 'a' && c <= 'z') c -= 32;
    return Value::text(s);
  });
  reg("lower", [](const Args& a, int line) {
    needArgs(a, 1, 1, "lower", line);
    return Value::text(lowerAscii(text(a[0])));
  });
  reg("trim", [](const Args& a, int line) {
    needArgs(a, 1, 1, "trim", line);
    return Value::text(trim(text(a[0])));
  });
  reg("split", [](const Args& a, int line) {
    needArgs(a, 1, 2, "split", line);
    std::string s = text(a[0]);
    std::string delim = a.size() == 2 ? text(a[1]) : " ";
    auto arr = std::make_shared<std::vector<Value>>();
    if (delim.empty()) {
      for (auto& ch : utf8Chars(s)) arr->push_back(Value::text(ch));
      return Value::array(arr);
    }
    size_t i = 0;
    while (i <= s.size()) {
      size_t p = s.find(delim, i);
      arr->push_back(Value::text(s.substr(i, p == std::string::npos ? std::string::npos : p - i)));
      if (p == std::string::npos) break;
      i = p + delim.size();
    }
    return Value::array(arr);
  });
  reg("join", [](const Args& a, int line) {
    needArgs(a, 2, 2, "join", line);
    if (a[0].type != Value::Array) fail("E_TYPE", "join 需要数组", "join needs ARRAY", line);
    std::string r;
    for (size_t i = 0; i < a[0].arr->size(); i++) {
      if (i) r += text(a[1]);
      r += (*a[0].arr)[i].display();
    }
    return Value::text(r);
  });
  reg("replace", [](const Args& a, int line) {
    needArgs(a, 3, 3, "replace", line);
    std::string s = text(a[0]), from = text(a[1]), to = text(a[2]);
    if (from.empty()) return Value::text(s);
    std::string r; size_t i = 0;
    while (true) {
      size_t p = s.find(from, i);
      if (p == std::string::npos) { r += s.substr(i); break; }
      r += s.substr(i, p - i) + to;
      i = p + from.size();
    }
    return Value::text(r);
  });
  reg("substr", [](const Args& a, int line) {
    needArgs(a, 2, 3, "substr", line);
    auto chars = utf8Chars(text(a[0]));
    int64_t start = (int64_t)num(a[1], "substr", line);
    int64_t count = a.size() == 3 ? (int64_t)num(a[2], "substr", line) : (int64_t)chars.size();
    if (start < 0) start += (int64_t)chars.size();
    std::string r;
    for (int64_t i = start; i < (int64_t)chars.size() && i < start + count; i++)
      if (i >= 0) r += chars[(size_t)i];
    return Value::text(r);
  });
  reg("starts_with", [](const Args& a, int line) {
    needArgs(a, 2, 2, "starts_with", line);
    return Value::boolean(text(a[0]).rfind(text(a[1]), 0) == 0);
  });
  reg("ends_with", [](const Args& a, int line) {
    needArgs(a, 2, 2, "ends_with", line);
    std::string s = text(a[0]), suf = text(a[1]);
    return Value::boolean(s.size() >= suf.size() && s.compare(s.size() - suf.size(), suf.size(), suf) == 0);
  });

  // math
  auto math1 = [&](const char* name, double (*f)(double)) {
    reg(name, [f, name](const Args& a, int line) {
      needArgs(a, 1, 1, name, line);
      return Value::real(f(num(a[0], name, line)));
    });
  };
  reg("abs", [](const Args& a, int line) {
    needArgs(a, 1, 1, "abs", line);
    return a[0].type == Value::Int ? Value::integer(std::llabs(a[0].i))
                                   : Value::real(std::fabs(num(a[0], "abs", line)));
  });
  math1("sqrt", [](double x) { return std::sqrt(x); });
  math1("exp", [](double x) { return std::exp(x); });
  math1("log", [](double x) { return std::log(x); });
  math1("log10", [](double x) { return std::log10(x); });
  math1("sin", [](double x) { return std::sin(x); });
  math1("cos", [](double x) { return std::cos(x); });
  math1("tan", [](double x) { return std::tan(x); });
  math1("asin", [](double x) { return std::asin(x); });
  math1("acos", [](double x) { return std::acos(x); });
  math1("atan", [](double x) { return std::atan(x); });
  math1("floor", [](double x) { return std::floor(x); });
  math1("ceil", [](double x) { return std::ceil(x); });
  reg("round", [](const Args& a, int line) {
    needArgs(a, 1, 2, "round", line);
    double x = num(a[0], "round", line);
    int digits = a.size() == 2 ? (int)num(a[1], "round", line) : 0;
    double m = std::pow(10.0, digits);
    return Value::real(std::round(x * m) / m);
  });
  reg("pow", [](const Args& a, int line) {
    needArgs(a, 2, 2, "pow", line);
    return Value::real(std::pow(num(a[0], "pow", line), num(a[1], "pow", line)));
  });
  reg("min", [](const Args& a, int line) {
    if (a.empty()) fail("E_ARITY", "min 需要参数", "min needs arguments", line);
    if (a.size() == 1 && a[0].type == Value::Array) {
      double m = 1e300;
      for (auto& v : *a[0].arr) m = std::min(m, num(v, "min", line));
      return numResult(m);
    }
    double m = num(a[0], "min", line);
    for (size_t i = 1; i < a.size(); i++) m = std::min(m, num(a[i], "min", line));
    return numResult(m);
  });
  reg("max", [](const Args& a, int line) {
    if (a.empty()) fail("E_ARITY", "max 需要参数", "max needs arguments", line);
    if (a.size() == 1 && a[0].type == Value::Array) {
      double m = -1e300;
      for (auto& v : *a[0].arr) m = std::max(m, num(v, "max", line));
      return numResult(m);
    }
    double m = num(a[0], "max", line);
    for (size_t i = 1; i < a.size(); i++) m = std::max(m, num(a[i], "max", line));
    return numResult(m);
  });
  reg("random", [](const Args& a, int line) {
    needArgs(a, 0, 0, "random", line);
    std::uniform_real_distribution<double> d(0.0, 1.0);
    return Value::real(d(rng()));
  });
  reg("random_int", [](const Args& a, int line) {
    needArgs(a, 2, 2, "random_int", line);
    int64_t lo = (int64_t)num(a[0], "random_int", line);
    int64_t hi = (int64_t)num(a[1], "random_int", line);
    std::uniform_int_distribution<int64_t> d(lo, hi);
    return Value::integer(d(rng()));
  });
  reg("seed", [](const Args& a, int line) {
    needArgs(a, 1, 1, "seed", line);
    rng().seed((uint64_t)num(a[0], "seed", line));
    return Value::null();
  });
  reg("now", [](const Args&, int) {
    double t = std::chrono::duration<double>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    return Value::real(t);
  });
  reg("sleep", [](const Args& a, int line) {
    needArgs(a, 1, 1, "sleep", line);
    std::this_thread::sleep_for(std::chrono::milliseconds((int64_t)num(a[0], "sleep", line)));
    return Value::null();
  });

  // file IO
  reg("read_file", [](const Args& a, int line) {
    needArgs(a, 1, 1, "read_file", line);
    bool ok = false;
    std::string data = readFileBytes(text(a[0]), ok);
    if (!ok) fail("E_FILE", "无法读取文件: " + text(a[0]), "cannot read file: " + text(a[0]), line);
    return Value::text(data);
  });
  reg("write_file", [](const Args& a, int line) {
    needArgs(a, 2, 2, "write_file", line);
    if (!writeFileBytes(text(a[0]), text(a[1])))
      fail("E_FILE", "无法写入文件: " + text(a[0]), "cannot write file: " + text(a[0]), line);
    return Value::boolean(true);
  });
  reg("append_file", [](const Args& a, int line) {
    needArgs(a, 2, 2, "append_file", line);
    FILE* f = std::fopen(text(a[0]).c_str(), "ab");
    if (!f) fail("E_FILE", "无法追加文件: " + text(a[0]), "cannot append file: " + text(a[0]), line);
    std::string d = text(a[1]);
    std::fwrite(d.data(), 1, d.size(), f);
    std::fclose(f);
    return Value::boolean(true);
  });
  reg("file_exists", [](const Args& a, int line) {
    needArgs(a, 1, 1, "file_exists", line);
    return Value::boolean(fileExists(text(a[0])));
  });
  reg("args", [](const Args&, int) {
    auto arr = std::make_shared<std::vector<Value>>();
    if (g_rt) for (auto& s : g_rt->args) arr->push_back(Value::text(s));
    return Value::array(arr);
  });
  reg("env", [](const Args& a, int line) {
    needArgs(a, 1, 1, "env", line);
    const char* v = std::getenv(text(a[0]).c_str());
    return v ? Value::text(v) : Value::null();
  });
  reg("assert", [](const Args& a, int line) {
    needArgs(a, 1, 2, "assert", line);
    if (!a[0].truthy()) {
      std::string msg = a.size() == 2 ? text(a[1]) : "assertion failed";
      fail("E_ASSERT", "断言失败: " + msg, "assertion failed: " + msg, line);
    }
    return Value::boolean(true);
  });
  reg("exit", [](const Args& a, int) {
    std::exit(a.empty() ? 0 : (int)a[0].asDouble());
    return Value::null();
  });
  reg("hash", [](const Args& a, int line) {
    needArgs(a, 1, 1, "hash", line);
    return Value::text(sha256Hex(text(a[0])));
  });

  // statistics / calculus / linear algebra (数值近似 where applicable)
  auto numArray = [](const Value& v, const char* name, int line) {
    if (v.type != Value::Array)
      fail("E_TYPE", std::string(name) + " 需要数组", std::string(name) + " needs ARRAY", line);
    std::vector<double> out;
    for (auto& x : *v.arr) out.push_back(num(x, name, line));
    return out;
  };
  reg("sum", [numArray](const Args& a, int line) {
    needArgs(a, 1, 1, "sum", line);
    double s = 0;
    for (double x : numArray(a[0], "sum", line)) s += x;
    return numResult(s);
  });
  reg("mean", [numArray](const Args& a, int line) {
    needArgs(a, 1, 1, "mean", line);
    auto xs = numArray(a[0], "mean", line);
    if (xs.empty()) fail("E_MATH", "空数组没有平均值", "mean of empty array", line);
    double s = 0; for (double x : xs) s += x;
    return Value::real(s / (double)xs.size());
  });
  reg("median", [numArray](const Args& a, int line) {
    needArgs(a, 1, 1, "median", line);
    auto xs = numArray(a[0], "median", line);
    if (xs.empty()) fail("E_MATH", "空数组没有中位数", "median of empty array", line);
    std::sort(xs.begin(), xs.end());
    size_t n = xs.size();
    return Value::real(n % 2 ? xs[n / 2] : (xs[n / 2 - 1] + xs[n / 2]) / 2);
  });
  reg("variance", [numArray](const Args& a, int line) {
    needArgs(a, 1, 1, "variance", line);
    auto xs = numArray(a[0], "variance", line);
    if (xs.empty()) fail("E_MATH", "空数组没有方差", "variance of empty array", line);
    double m = 0; for (double x : xs) m += x; m /= (double)xs.size();
    double s = 0; for (double x : xs) s += (x - m) * (x - m);
    return Value::real(s / (double)xs.size());
  });
  reg("stdev", [numArray](const Args& a, int line) {
    needArgs(a, 1, 1, "stdev", line);
    auto xs = numArray(a[0], "stdev", line);
    if (xs.empty()) fail("E_MATH", "空数组没有标准差", "stdev of empty array", line);
    double m = 0; for (double x : xs) m += x; m /= (double)xs.size();
    double s = 0; for (double x : xs) s += (x - m) * (x - m);
    return Value::real(std::sqrt(s / (double)xs.size()));
  });
  reg("derivative", [](const Args& a, int line) {
    // 数值近似：中心差分
    needArgs(a, 2, 3, "derivative", line);
    double x = num(a[1], "derivative", line);
    double h = a.size() == 3 ? num(a[2], "derivative", line) : 1e-6;
    double fp = num(callValue(a[0], {Value::real(x + h)}, line), "derivative", line);
    double fm = num(callValue(a[0], {Value::real(x - h)}, line), "derivative", line);
    return Value::real((fp - fm) / (2 * h));
  });
  reg("integrate", [](const Args& a, int line) {
    // 数值近似：Simpson 法
    needArgs(a, 3, 4, "integrate", line);
    double lo = num(a[1], "integrate", line), hi = num(a[2], "integrate", line);
    int n = a.size() == 4 ? (int)num(a[3], "integrate", line) : 1000;
    if (n % 2) n++;
    double h = (hi - lo) / n;
    double s = num(callValue(a[0], {Value::real(lo)}, line), "integrate", line) +
               num(callValue(a[0], {Value::real(hi)}, line), "integrate", line);
    for (int i = 1; i < n; i++) {
      double fx = num(callValue(a[0], {Value::real(lo + i * h)}, line), "integrate", line);
      s += (i % 2 ? 4 : 2) * fx;
    }
    return Value::real(s * h / 3);
  });
  auto matrix = [numArray](const Value& v, const char* name, int line) {
    if (v.type != Value::Array)
      fail("E_TYPE", std::string(name) + " 需要矩阵（数组的数组）", std::string(name) + " needs a matrix", line);
    std::vector<std::vector<double>> m;
    for (auto& row : *v.arr) m.push_back(numArray(row, name, line));
    return m;
  };
  reg("mat_mul", [matrix](const Args& a, int line) {
    needArgs(a, 2, 2, "mat_mul", line);
    auto A = matrix(a[0], "mat_mul", line), B = matrix(a[1], "mat_mul", line);
    if (A.empty() || B.empty() || A[0].size() != B.size())
      fail("E_MATH", "矩阵维度不匹配", "matrix dimensions do not match", line);
    auto out = std::make_shared<std::vector<Value>>();
    for (size_t i = 0; i < A.size(); i++) {
      auto row = std::make_shared<std::vector<Value>>();
      for (size_t j = 0; j < B[0].size(); j++) {
        double s = 0;
        for (size_t k = 0; k < B.size(); k++) s += A[i][k] * B[k][j];
        row->push_back(numResult(s));
      }
      out->push_back(Value::array(row));
    }
    return Value::array(out);
  });
  reg("det", [matrix](const Args& a, int line) {
    needArgs(a, 1, 1, "det", line);
    auto m = matrix(a[0], "det", line);
    size_t n = m.size();
    for (auto& row : m)
      if (row.size() != n) fail("E_MATH", "行列式需要方阵", "det needs a square matrix", line);
    double det = 1;
    for (size_t i = 0; i < n; i++) {
      size_t piv = i;
      for (size_t r = i; r < n; r++) if (std::fabs(m[r][i]) > std::fabs(m[piv][i])) piv = r;
      if (std::fabs(m[piv][i]) < 1e-12) return Value::real(0);
      if (piv != i) { std::swap(m[piv], m[i]); det = -det; }
      det *= m[i][i];
      for (size_t r = i + 1; r < n; r++) {
        double f = m[r][i] / m[i][i];
        for (size_t c = i; c < n; c++) m[r][c] -= f * m[i][c];
      }
    }
    return numResult(det);
  });
  reg("solve_linear", [matrix, numArray](const Args& a, int line) {
    needArgs(a, 2, 2, "solve_linear", line);
    auto m = matrix(a[0], "solve_linear", line);
    auto b = numArray(a[1], "solve_linear", line);
    size_t n = m.size();
    if (b.size() != n) fail("E_MATH", "方程组维度不匹配", "linear system dimension mismatch", line);
    for (size_t i = 0; i < n; i++) m[i].push_back(b[i]);
    for (size_t i = 0; i < n; i++) {
      size_t piv = i;
      for (size_t r = i; r < n; r++) if (std::fabs(m[r][i]) > std::fabs(m[piv][i])) piv = r;
      if (std::fabs(m[piv][i]) < 1e-12)
        fail("E_MATH", "方程组无唯一解", "linear system has no unique solution", line);
      std::swap(m[piv], m[i]);
      for (size_t r = 0; r < n; r++) {
        if (r == i) continue;
        double f = m[r][i] / m[i][i];
        for (size_t c = i; c <= n; c++) m[r][c] -= f * m[i][c];
      }
    }
    auto out = std::make_shared<std::vector<Value>>();
    for (size_t i = 0; i < n; i++) out->push_back(numResult(m[i][n] / m[i][i]));
    return Value::array(out);
  });

  // physics (精确公式)
  reg("kinetic_energy", [](const Args& a, int line) {
    needArgs(a, 2, 2, "kinetic_energy", line);
    double m = num(a[0], "kinetic_energy", line), v = num(a[1], "kinetic_energy", line);
    return Value::real(0.5 * m * v * v);
  });
  reg("potential_energy", [](const Args& a, int line) {
    needArgs(a, 2, 3, "potential_energy", line);
    double m = num(a[0], "potential_energy", line), h = num(a[1], "potential_energy", line);
    double gg = a.size() == 3 ? num(a[2], "potential_energy", line) : 9.80665;
    return Value::real(m * gg * h);
  });
  reg("force", [](const Args& a, int line) {
    needArgs(a, 2, 2, "force", line);
    return Value::real(num(a[0], "force", line) * num(a[1], "force", line));
  });
  reg("ohm_voltage", [](const Args& a, int line) {
    needArgs(a, 2, 2, "ohm_voltage", line);
    return Value::real(num(a[0], "ohm_voltage", line) * num(a[1], "ohm_voltage", line));
  });
  reg("wave_speed", [](const Args& a, int line) {
    needArgs(a, 2, 2, "wave_speed", line);
    return Value::real(num(a[0], "wave_speed", line) * num(a[1], "wave_speed", line));
  });
  reg("celsius_to_kelvin", [](const Args& a, int line) {
    needArgs(a, 1, 1, "celsius_to_kelvin", line);
    return Value::real(num(a[0], "celsius_to_kelvin", line) + 273.15);
  });

  // chemistry
  reg("molar_mass", [](const Args& a, int line) {
    needArgs(a, 1, 1, "molar_mass", line);
    std::string f = text(a[0]);
    size_t pos = 0;
    auto counts = parseFormula(f, pos, line);
    double total = 0;
    for (auto& kv : counts) {
      auto it = elementMass().find(kv.first);
      if (it == elementMass().end())
        fail("E_CHEM", "未知元素: " + kv.first + "（内置表覆盖 30 种常见元素）",
             "unknown element: " + kv.first, line);
      total += it->second * kv.second;
    }
    return Value::real(total);
  });
  reg("balance_equation", [](const Args& a, int line) {
    // 配平简单方程式，如 "H2 + O2 -> H2O" -> "2H2 + O2 -> 2H2O"（精确整数解）
    needArgs(a, 1, 1, "balance_equation", line);
    std::string eq = text(a[0]);
    size_t arrow = eq.find("->");
    if (arrow == std::string::npos) arrow = eq.find('=');
    if (arrow == std::string::npos)
      fail("E_CHEM", "方程式需要 -> 分隔反应物与产物", "equation needs -> separator", line);
    auto left = splitTrim(eq.substr(0, arrow), '+');
    auto right = splitTrim(eq.substr(arrow + (eq[arrow] == '-' ? 2 : 1)), '+');
    std::vector<std::string> species;
    std::vector<std::map<std::string, double>> comps;
    std::vector<std::string> elements;
    auto addSide = [&](std::vector<std::string>& side) {
      for (auto& term : side) {
        double coeff;
        std::string formula = stripCoeff(term, coeff);
        size_t pos = 0;
        auto counts = parseFormula(formula, pos, line);
        species.push_back(formula);
        comps.push_back(counts);
        for (auto& kv : counts)
          if (std::find(elements.begin(), elements.end(), kv.first) == elements.end())
            elements.push_back(kv.first);
      }
    };
    size_t nLeft = left.size();
    addSide(left);
    addSide(right);
    size_t nSpec = species.size(), nEl = elements.size();
    // matrix elements x species, right side negated; find nullspace via RREF
    std::vector<std::vector<double>> m(nEl, std::vector<double>(nSpec, 0));
    for (size_t j = 0; j < nSpec; j++)
      for (size_t i = 0; i < nEl; i++) {
        auto it = comps[j].find(elements[i]);
        if (it != comps[j].end()) m[i][j] = (j < nLeft ? 1 : -1) * it->second;
      }
    std::vector<int> pivotCol;
    size_t row = 0;
    for (size_t col = 0; col < nSpec && row < nEl; col++) {
      size_t piv = row;
      for (size_t r = row; r < nEl; r++)
        if (std::fabs(m[r][col]) > std::fabs(m[piv][col])) piv = r;
      if (std::fabs(m[piv][col]) < 1e-9) continue;
      std::swap(m[piv], m[row]);
      double d = m[row][col];
      for (size_t c = 0; c < nSpec; c++) m[row][c] /= d;
      for (size_t r = 0; r < nEl; r++) {
        if (r == row) continue;
        double f = m[r][col];
        for (size_t c = 0; c < nSpec; c++) m[r][c] -= f * m[row][c];
      }
      pivotCol.push_back((int)col);
      row++;
    }
    std::vector<double> sol(nSpec, 0);
    int freeCol = -1;
    for (size_t j = 0; j < nSpec; j++)
      if (std::find(pivotCol.begin(), pivotCol.end(), (int)j) == pivotCol.end()) freeCol = (int)j;
    if (freeCol < 0)
      fail("E_CHEM", "方程式无法配平（无非平凡解）", "equation cannot be balanced", line);
    sol[freeCol] = 1;
    for (size_t i = 0; i < pivotCol.size(); i++)
      sol[pivotCol[i]] = -m[i][freeCol];
    // scale to smallest positive integers
    for (int scale = 1; scale <= 100; scale++) {
      bool ok = true;
      for (double v : sol) {
        double s = v * scale;
        if (s <= 0.001 || std::fabs(s - std::round(s)) > 1e-6) { ok = false; break; }
      }
      if (ok) {
        for (auto& v : sol) v = std::round(v * scale);
        break;
      }
      if (scale == 100)
        fail("E_CHEM", "方程式无法配平为正整数系数", "no positive integer balance found", line);
    }
    std::string out;
    for (size_t j = 0; j < nSpec; j++) {
      if (j == nLeft) out += " -> ";
      else if (j) out += " + ";
      if (sol[j] != 1) out += std::to_string((long long)sol[j]);
      out += species[j];
    }
    return Value::text(out);
  });

  // JSON / data
  reg("json_parse", [](const Args& a, int line) {
    needArgs(a, 1, 1, "json_parse", line);
    return jsonParse(text(a[0]), line);
  });
  reg("json_stringify", [](const Args& a, int line) {
    needArgs(a, 1, 1, "json_stringify", line);
    return Value::text(jsonStringify(a[0]));
  });
  reg("read_data", [](const Args& a, int line) {
    needArgs(a, 1, 1, "read_data", line);
    bool ok = false;
    std::string data = readFileBytes(text(a[0]), ok);
    if (!ok) fail("E_FILE", "无法读取数据文件: " + text(a[0]), "cannot read data file", line);
    return jsonParse(data, line);
  });
  reg("write_data", [](const Args& a, int line) {
    needArgs(a, 2, 2, "write_data", line);
    if (!writeFileBytes(text(a[0]), jsonStringify(a[1])))
      fail("E_FILE", "无法写入数据文件: " + text(a[0]), "cannot write data file", line);
    return Value::boolean(true);
  });

  // parallel
  reg("parallel_map", [](const Args& a, int line) {
    needArgs(a, 2, 2, "parallel_map", line);
    if (a[0].type != Value::Array) fail("E_TYPE", "parallel_map 需要数组", "parallel_map needs ARRAY", line);
    size_t n = a[0].arr->size();
    auto out = std::make_shared<std::vector<Value>>(n);
    std::vector<std::exception_ptr> errors(n);
    unsigned hw = std::max(1u, std::thread::hardware_concurrency());
    Runtime* rt = g_rt;
    std::vector<std::thread> threads;
    for (size_t t = 0; t < std::min<size_t>(hw, std::max<size_t>(n, 1)); t++) {
      threads.emplace_back([&, t, hw]() {
        g_rt = rt;
        for (size_t i = t; i < n; i += hw) {
          try { (*out)[i] = callValue(a[1], {(*a[0].arr)[i]}, line); }
          catch (...) { errors[i] = std::current_exception(); }
        }
      });
    }
    for (auto& th : threads) th.join();
    for (auto& e : errors) if (e) std::rethrow_exception(e);
    return Value::array(out);
  });
  reg("__parallel_for", [](const Args& a, int line) {
    needArgs(a, 4, 4, "PARALLEL FOR", line);
    double start = num(a[0], "PARALLEL FOR", line);
    double end = num(a[1], "PARALLEL FOR", line);
    double step = num(a[2], "PARALLEL FOR", line);
    if (step == 0) fail("E_MATH", "步长不能为零", "step cannot be zero", line);
    std::vector<double> values;
    for (double x = start; step > 0 ? x <= end : x >= end; x += step) values.push_back(x);
    std::vector<std::exception_ptr> errors(values.size());
    unsigned hw = std::max(1u, std::thread::hardware_concurrency());
    Runtime* rt = g_rt;
    std::vector<std::thread> threads;
    for (size_t t = 0; t < std::min<size_t>(hw, std::max<size_t>(values.size(), 1)); t++) {
      threads.emplace_back([&, t, hw]() {
        g_rt = rt;
        for (size_t i = t; i < values.size(); i += hw) {
          try { callValue(a[3], {numResult(values[i])}, line); }
          catch (...) { errors[i] = std::current_exception(); }
        }
      });
    }
    for (auto& th : threads) th.join();
    for (auto& e : errors) if (e) std::rethrow_exception(e);
    return Value::null();
  });

  // AI helpers (same pipeline as AI instructions)
  reg("ai_ask", [](const Args& a, int line) {
    needArgs(a, 1, 1, "ai_ask", line);
    return aiInstruction("ASK", text(a[0]), "", "", line);
  });
  // AIAPI((url), key, intensity[, model]) — runtime-only config, key never saved
  reg("aiapi", [](const Args& a, int line) {
    if (a.size() < 2 || a.size() > 4)
      fail("E_ARGS", "AIAPI 需要 (地址, 密钥, 强度[, 模型])", "AIAPI needs (url, key, intensity[, model])", line);
    if (!g_rt) fail("E_AI", "AIAPI 只能在运行时设置", "AIAPI needs a runtime", line);
    g_rt->apiBase = text(a[0]);
    g_rt->apiKey = text(a[1]);
    if (a.size() >= 3) {
      std::string lv = text(a[2]);
      for (auto& c : lv) if (c >= 'a' && c <= 'z') c -= 32;
      if (lv != "LOW" && lv != "MEDIUM" && lv != "HIGH" && lv != "ULTRA" && lv != "MAX")
        fail("E_AI", "思考强度只能是 low/medium/high/ultra/max", "intensity must be low/medium/high/ultra/max", line);
      g_rt->intensity = lv;
    }
    if (a.size() >= 4) g_rt->model = text(a[3]);
    g_rt->backend = "API";
    return Value::text("AIAPI 已设置: " + g_rt->apiBase + " 强度 " + g_rt->intensity + "（密钥仅存内存）");
  });
  // think((max)) — set thinking intensity alone
  reg("think_level", [](const Args& a, int line) {
    needArgs(a, 1, 1, "think", line);
    std::string lv = text(a[0]);
    for (auto& c : lv) if (c >= 'a' && c <= 'z') c -= 32;
    if (lv != "LOW" && lv != "MEDIUM" && lv != "HIGH" && lv != "ULTRA" && lv != "MAX")
      fail("E_AI", "思考强度只能是 low/medium/high/ultra/max", "intensity must be low/medium/high/ultra/max", line);
    if (g_rt) g_rt->intensity = lv;
    return Value::text("思考强度已设为 " + lv);
  });

  // ---- 0.2.1 standard library additions ----
  reg("clamp", [](const Args& a, int line) {
    needArgs(a, 3, 3, "clamp", line);
    double x = num(a[0], "clamp", line), lo = num(a[1], "clamp", line), hi = num(a[2], "clamp", line);
    return numResult(std::min(hi, std::max(lo, x)));
  });
  reg("sign", [](const Args& a, int line) {
    needArgs(a, 1, 1, "sign", line);
    double x = num(a[0], "sign", line);
    return Value::integer(x > 0 ? 1 : x < 0 ? -1 : 0);
  });
  reg("gcd", [](const Args& a, int line) {
    needArgs(a, 2, 2, "gcd", line);
    int64_t x = std::llabs((int64_t)num(a[0], "gcd", line));
    int64_t y = std::llabs((int64_t)num(a[1], "gcd", line));
    while (y) { int64_t t = x % y; x = y; y = t; }
    return Value::integer(x);
  });
  reg("lcm", [](const Args& a, int line) {
    needArgs(a, 2, 2, "lcm", line);
    int64_t x = std::llabs((int64_t)num(a[0], "lcm", line));
    int64_t y = std::llabs((int64_t)num(a[1], "lcm", line));
    if (!x || !y) return Value::integer(0);
    int64_t g = x, t = y;
    while (t) { int64_t r = g % t; g = t; t = r; }
    return Value::integer(x / g * y);
  });
  reg("factorial", [](const Args& a, int line) {
    needArgs(a, 1, 1, "factorial", line);
    int64_t n = (int64_t)num(a[0], "factorial", line);
    if (n < 0) fail("E_MATH", "factorial 需要非负整数", "factorial needs a non-negative integer", line);
    double r = 1;
    for (int64_t i = 2; i <= n; i++) r *= (double)i;
    return numResult(r);
  });
  reg("shuffle", [](const Args& a, int line) {
    needArgs(a, 1, 1, "shuffle", line);
    if (a[0].type != Value::Array) fail("E_TYPE", "shuffle 需要数组", "shuffle needs ARRAY", line);
    auto arr = std::make_shared<std::vector<Value>>(*a[0].arr);
    std::shuffle(arr->begin(), arr->end(), rng());
    return Value::array(arr);
  });
  reg("unique", [](const Args& a, int line) {
    needArgs(a, 1, 1, "unique", line);
    if (a[0].type != Value::Array) fail("E_TYPE", "unique 需要数组", "unique needs ARRAY", line);
    auto arr = std::make_shared<std::vector<Value>>();
    for (auto& v : *a[0].arr) {
      bool seen = false;
      for (auto& u : *arr) if (u.display() == v.display() && u.type == v.type) { seen = true; break; }
      if (!seen) arr->push_back(v);
    }
    return Value::array(arr);
  });
  reg("flatten", [](const Args& a, int line) {
    needArgs(a, 1, 1, "flatten", line);
    if (a[0].type != Value::Array) fail("E_TYPE", "flatten 需要数组", "flatten needs ARRAY", line);
    auto arr = std::make_shared<std::vector<Value>>();
    std::function<void(const Value&)> walk = [&](const Value& v) {
      if (v.type == Value::Array) for (auto& x : *v.arr) walk(x);
      else arr->push_back(v);
    };
    walk(a[0]);
    return Value::array(arr);
  });
  reg("slice", [](const Args& a, int line) {
    needArgs(a, 2, 3, "slice", line);
    int64_t lo = (int64_t)num(a[1], "slice", line);
    if (a[0].type == Value::Array) {
      int64_t n = (int64_t)a[0].arr->size();
      int64_t hi = a.size() == 3 ? (int64_t)num(a[2], "slice", line) : n;
      if (lo < 0) lo += n;
      if (hi < 0) hi += n;
      lo = std::max<int64_t>(0, std::min(lo, n));
      hi = std::max<int64_t>(lo, std::min(hi, n));
      auto arr = std::make_shared<std::vector<Value>>(a[0].arr->begin() + lo, a[0].arr->begin() + hi);
      return Value::array(arr);
    }
    auto chars = utf8Chars(text(a[0]));
    int64_t n = (int64_t)chars.size();
    int64_t hi = a.size() == 3 ? (int64_t)num(a[2], "slice", line) : n;
    if (lo < 0) lo += n;
    if (hi < 0) hi += n;
    lo = std::max<int64_t>(0, std::min(lo, n));
    hi = std::max<int64_t>(lo, std::min(hi, n));
    std::string out;
    for (int64_t i = lo; i < hi; i++) out += chars[(size_t)i];
    return Value::text(out);
  });
  reg("repeat", [](const Args& a, int line) {
    needArgs(a, 2, 2, "repeat", line);
    int64_t n = (int64_t)num(a[1], "repeat", line);
    if (n < 0) fail("E_MATH", "repeat 次数不能为负", "repeat count cannot be negative", line);
    std::string out;
    for (int64_t i = 0; i < n; i++) out += text(a[0]);
    return Value::text(out);
  });
  reg("pad_left", [](const Args& a, int line) {
    needArgs(a, 2, 3, "pad_left", line);
    std::string s = text(a[0]);
    int64_t w = (int64_t)num(a[1], "pad_left", line);
    std::string pad = a.size() == 3 ? text(a[2]) : " ";
    if (pad.empty()) pad = " ";
    while ((int64_t)utf8Chars(s).size() < w) s = pad + s;
    return Value::text(s);
  });
  reg("pad_right", [](const Args& a, int line) {
    needArgs(a, 2, 3, "pad_right", line);
    std::string s = text(a[0]);
    int64_t w = (int64_t)num(a[1], "pad_right", line);
    std::string pad = a.size() == 3 ? text(a[2]) : " ";
    if (pad.empty()) pad = " ";
    while ((int64_t)utf8Chars(s).size() < w) s += pad;
    return Value::text(s);
  });
  reg("base64_encode", [](const Args& a, int line) {
    needArgs(a, 1, 1, "base64_encode", line);
    static const char* T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string s = text(a[0]), out;
    for (size_t i = 0; i < s.size(); i += 3) {
      int rem = (int)std::min<size_t>(3, s.size() - i);
      uint32_t v = 0;
      for (int j = 0; j < 3; j++) v = (v << 8) | (j < rem ? (unsigned char)s[i + j] : 0);
      out += T[(v >> 18) & 63]; out += T[(v >> 12) & 63];
      out += rem > 1 ? T[(v >> 6) & 63] : '=';
      out += rem > 2 ? T[v & 63] : '=';
    }
    return Value::text(out);
  });
  reg("base64_decode", [](const Args& a, int line) {
    needArgs(a, 1, 1, "base64_decode", line);
    std::string s = text(a[0]), out;
    auto val = [](char c) -> int {
      if (c >= 'A' && c <= 'Z') return c - 'A';
      if (c >= 'a' && c <= 'z') return c - 'a' + 26;
      if (c >= '0' && c <= '9') return c - '0' + 52;
      if (c == '+') return 62;
      if (c == '/') return 63;
      return -1;
    };
    int buf = 0, bits = 0;
    for (char c : s) {
      if (c == '=' || c == '\n' || c == '\r' || c == ' ') continue;
      int v = val(c);
      if (v < 0) fail("E_TEXT", "base64 字符无效", "invalid base64 character", line);
      buf = (buf << 6) | v; bits += 6;
      if (bits >= 8) { bits -= 8; out += (char)((buf >> bits) & 0xFF); }
    }
    return Value::text(out);
  });
  reg("url_encode", [](const Args& a, int line) {
    needArgs(a, 1, 1, "url_encode", line);
    std::string s = text(a[0]), out;
    char hex[4];
    for (unsigned char c : s) {
      if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') out += (char)c;
      else { std::snprintf(hex, sizeof hex, "%%%02X", c); out += hex; }
    }
    return Value::text(out);
  });
  reg("url_decode", [](const Args& a, int line) {
    needArgs(a, 1, 1, "url_decode", line);
    std::string s = text(a[0]), out;
    for (size_t i = 0; i < s.size(); i++) {
      if (s[i] == '%' && i + 2 < s.size()) {
        out += (char)std::strtol(s.substr(i + 1, 2).c_str(), nullptr, 16);
        i += 2;
      } else if (s[i] == '+') out += ' ';
      else out += s[i];
    }
    return Value::text(out);
  });
  reg("uuid", [](const Args& a, int line) {
    needArgs(a, 0, 0, "uuid", line);
    uint64_t x = rng()(), y = rng()();
    x = (x & 0xFFFFFFFFFFFF0FFFULL) | 0x4000ULL;
    y = (y & 0x3FFFFFFFFFFFFFFFULL) | 0x8000000000000000ULL;
    char buf[40];
    std::snprintf(buf, sizeof buf, "%08x-%04x-%04x-%04x-%012llx",
                  (unsigned)(x >> 32), (unsigned)((x >> 16) & 0xFFFF), (unsigned)(x & 0xFFFF),
                  (unsigned)(y >> 48), (unsigned long long)(y & 0xFFFFFFFFFFFFULL));
    return Value::text(buf);
  });
  reg("today", [](const Args& a, int line) {
    needArgs(a, 0, 0, "today", line);
    std::time_t t = std::time(nullptr);
    std::tm tmv{};
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    char buf[16];
    std::strftime(buf, sizeof buf, "%Y-%m-%d", &tmv);
    return Value::text(buf);
  });
  reg("format_time", [](const Args& a, int line) {
    needArgs(a, 1, 2, "format_time", line);
    std::time_t t = a.size() == 2 ? (std::time_t)num(a[1], "format_time", line) : std::time(nullptr);
    std::tm tmv{};
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    char buf[256];
    std::strftime(buf, sizeof buf, text(a[0]).c_str(), &tmv);
    return Value::text(buf);
  });
  // ---- 0.2.2 standard library additions ----
  reg("is_prime", [](const Args& a, int line) {
    needArgs(a, 1, 1, "is_prime", line);
    double x = num(a[0], "is_prime", line);
    if (x < 2 || x != std::floor(x)) return Value::boolean(false);
    int64_t n = (int64_t)x;
    if (n % 2 == 0) return Value::boolean(n == 2);
    for (int64_t d = 3; d <= n / d; d += 2)
      if (n % d == 0) return Value::boolean(false);
    return Value::boolean(true);
  });
  reg("index_of", [](const Args& a, int line) {
    needArgs(a, 2, 2, "index_of", line);
    if (a[0].type == Value::Array) {
      for (size_t i = 0; i < a[0].arr->size(); i++) {
        const Value& v = (*a[0].arr)[i];
        if (v.display() == a[1].display() && v.type == a[1].type)
          return Value::integer((int64_t)i);
      }
      return Value::integer(-1);
    }
    if (a[0].type == Value::Text) {
      std::string needle = text(a[1]);
      if (needle.empty()) fail("E_TEXT", "index_of 查找内容不能为空", "index_of needle cannot be empty", line);
      size_t pos = a[0].s.find(needle);
      if (pos == std::string::npos) return Value::integer(-1);
      return Value::integer((int64_t)utf8Chars(a[0].s.substr(0, pos)).size());
    }
    fail("E_TYPE", "index_of 需要文本/数组", "index_of needs TEXT/ARRAY", line);
  });
  reg("count_of", [](const Args& a, int line) {
    needArgs(a, 2, 2, "count_of", line);
    if (a[0].type == Value::Array) {
      int64_t n = 0;
      for (auto& v : *a[0].arr)
        if (v.display() == a[1].display() && v.type == a[1].type) n++;
      return Value::integer(n);
    }
    if (a[0].type == Value::Text) {
      std::string needle = text(a[1]);
      if (needle.empty()) fail("E_TEXT", "count_of 查找内容不能为空", "count_of needle cannot be empty", line);
      int64_t n = 0;
      size_t pos = 0;
      while ((pos = a[0].s.find(needle, pos)) != std::string::npos) { n++; pos += needle.size(); }
      return Value::integer(n);
    }
    fail("E_TYPE", "count_of 需要文本/数组", "count_of needs TEXT/ARRAY", line);
  });
  // ---- 0.2.3 standard library additions ----
  reg("last_index_of", [](const Args& a, int line) {
    needArgs(a, 2, 2, "last_index_of", line);
    if (a[0].type == Value::Array) {
      for (size_t i = a[0].arr->size(); i-- > 0;) {
        const Value& v = (*a[0].arr)[i];
        if (v.display() == a[1].display() && v.type == a[1].type)
          return Value::integer((int64_t)i);
      }
      return Value::integer(-1);
    }
    if (a[0].type == Value::Text) {
      std::string needle = text(a[1]);
      if (needle.empty()) fail("E_TEXT", "last_index_of 查找内容不能为空", "last_index_of needle cannot be empty", line);
      size_t pos = a[0].s.rfind(needle);
      if (pos == std::string::npos) return Value::integer(-1);
      return Value::integer((int64_t)utf8Chars(a[0].s.substr(0, pos)).size());
    }
    fail("E_TYPE", "last_index_of 需要文本/数组", "last_index_of needs TEXT/ARRAY", line);
  });
  reg("mode", [](const Args& a, int line) {
    needArgs(a, 1, 1, "mode", line);
    if (a[0].type != Value::Array) fail("E_TYPE", "mode 需要数组", "mode needs ARRAY", line);
    if (a[0].arr->empty()) fail("E_MATH", "空数组没有众数", "mode of empty array", line);
    size_t best = 0, bestCount = 0;
    for (size_t i = 0; i < a[0].arr->size(); i++) {
      size_t n = 0;
      for (auto& v : *a[0].arr)
        if (v.display() == (*a[0].arr)[i].display() && v.type == (*a[0].arr)[i].type) n++;
      if (n > bestCount) { bestCount = n; best = i; }
    }
    return (*a[0].arr)[best];
  });
  reg("title_case", [](const Args& a, int line) {
    needArgs(a, 1, 1, "title_case", line);
    std::string s = text(a[0]);
    bool wordStart = true;
    for (auto& c : s) {
      if (c >= 'a' && c <= 'z') { if (wordStart) c -= 32; wordStart = false; }
      else if (c >= 'A' && c <= 'Z') { if (!wordStart) c += 32; wordStart = false; }
      else if (c == ' ' || c == '\t' || c == '\n') wordStart = true;
      else wordStart = false;
    }
    return Value::text(s);
  });
  // ---- 0.2.4 standard library additions ----
  reg("product", [](const Args& a, int line) {
    needArgs(a, 1, 1, "product", line);
    if (a[0].type != Value::Array) fail("E_TYPE", "product 需要数组", "product needs ARRAY", line);
    double r = 1;
    for (auto& v : *a[0].arr) r *= num(v, "product", line);
    return numResult(r);
  });
  reg("zip", [](const Args& a, int line) {
    needArgs(a, 2, 2, "zip", line);
    if (a[0].type != Value::Array || a[1].type != Value::Array)
      fail("E_TYPE", "zip 需要两个数组", "zip needs two ARRAYs", line);
    auto out = std::make_shared<std::vector<Value>>();
    size_t n = std::min(a[0].arr->size(), a[1].arr->size());
    for (size_t i = 0; i < n; i++) {
      auto pair = std::make_shared<std::vector<Value>>();
      pair->push_back((*a[0].arr)[i]);
      pair->push_back((*a[1].arr)[i]);
      out->push_back(Value::array(pair));
    }
    return Value::array(out);
  });
  reg("capitalize", [](const Args& a, int line) {
    needArgs(a, 1, 1, "capitalize", line);
    std::string s = text(a[0]);
    for (size_t i = 0; i < s.size(); i++) {
      char c = s[i];
      if (i == 0 && c >= 'a' && c <= 'z') s[i] = c - 32;
      else if (i > 0 && c >= 'A' && c <= 'Z') s[i] = c + 32;
    }
    return Value::text(s);
  });
  // ---- 0.2.5 standard library additions ----
  reg("chunk", [](const Args& a, int line) {
    needArgs(a, 2, 2, "chunk", line);
    if (a[0].type != Value::Array) fail("E_TYPE", "chunk 需要数组", "chunk needs ARRAY", line);
    double sz = num(a[1], "chunk", line);
    if (sz < 1 || sz != std::floor(sz))
      fail("E_MATH", "chunk 分块大小须为正整数", "chunk size must be a positive integer", line);
    auto out = std::make_shared<std::vector<Value>>();
    size_t step = (size_t)sz;
    for (size_t i = 0; i < a[0].arr->size(); i += step) {
      auto part = std::make_shared<std::vector<Value>>();
      for (size_t j = i; j < std::min(i + step, a[0].arr->size()); j++)
        part->push_back((*a[0].arr)[j]);
      out->push_back(Value::array(part));
    }
    return Value::array(out);
  });
  reg("swap_case", [](const Args& a, int line) {
    needArgs(a, 1, 1, "swap_case", line);
    std::string s = text(a[0]);
    for (auto& c : s) {
      if (c >= 'a' && c <= 'z') c -= 32;
      else if (c >= 'A' && c <= 'Z') c += 32;
    }
    return Value::text(s);
  });
  reg("is_palindrome", [](const Args& a, int line) {
    needArgs(a, 1, 1, "is_palindrome", line);
    auto chars = utf8Chars(text(a[0]));
    for (size_t i = 0; i < chars.size() / 2; i++)
      if (chars[i] != chars[chars.size() - 1 - i]) return Value::boolean(false);
    return Value::boolean(true);
  });
  // ---- 0.2.6 standard library additions ----
  reg("rotate", [](const Args& a, int line) {
    needArgs(a, 2, 2, "rotate", line);
    double x = num(a[1], "rotate", line);
    if (x != std::floor(x))
      fail("E_MATH", "rotate 位移须为整数", "rotate shift must be an integer", line);
    int64_t shift = (int64_t)x;
    if (a[0].type == Value::Array) {
      int64_t n = (int64_t)a[0].arr->size();
      auto out = std::make_shared<std::vector<Value>>();
      if (n == 0) return Value::array(out);
      int64_t k = ((shift % n) + n) % n;  // left rotation; negative shifts right
      for (int64_t i = 0; i < n; i++) out->push_back((*a[0].arr)[(size_t)((i + k) % n)]);
      return Value::array(out);
    }
    if (a[0].type == Value::Text) {
      auto chars = utf8Chars(a[0].s);
      int64_t n = (int64_t)chars.size();
      if (n == 0) return Value::text("");
      int64_t k = ((shift % n) + n) % n;
      std::string out;
      for (int64_t i = 0; i < n; i++) out += chars[(size_t)((i + k) % n)];
      return Value::text(out);
    }
    fail("E_TYPE", "rotate 需要数组或文本", "rotate needs ARRAY or TEXT", line);
  });
  reg("take", [](const Args& a, int line) {
    needArgs(a, 2, 2, "take", line);
    double x = num(a[1], "take", line);
    if (x < 0 || x != std::floor(x))
      fail("E_MATH", "take 个数须为非负整数", "take count must be a non-negative integer", line);
    int64_t count = (int64_t)x;
    if (a[0].type == Value::Array) {
      int64_t n = std::min(count, (int64_t)a[0].arr->size());
      auto out = std::make_shared<std::vector<Value>>(a[0].arr->begin(), a[0].arr->begin() + n);
      return Value::array(out);
    }
    if (a[0].type == Value::Text) {
      auto chars = utf8Chars(a[0].s);
      int64_t n = std::min(count, (int64_t)chars.size());
      std::string out;
      for (int64_t i = 0; i < n; i++) out += chars[(size_t)i];
      return Value::text(out);
    }
    fail("E_TYPE", "take 需要数组或文本", "take needs ARRAY or TEXT", line);
  });
  reg("drop", [](const Args& a, int line) {
    needArgs(a, 2, 2, "drop", line);
    double x = num(a[1], "drop", line);
    if (x < 0 || x != std::floor(x))
      fail("E_MATH", "drop 个数须为非负整数", "drop count must be a non-negative integer", line);
    int64_t count = (int64_t)x;
    if (a[0].type == Value::Array) {
      int64_t n = std::min(count, (int64_t)a[0].arr->size());
      auto out = std::make_shared<std::vector<Value>>(a[0].arr->begin() + n, a[0].arr->end());
      return Value::array(out);
    }
    if (a[0].type == Value::Text) {
      auto chars = utf8Chars(a[0].s);
      int64_t n = std::min(count, (int64_t)chars.size());
      std::string out;
      for (int64_t i = n; i < (int64_t)chars.size(); i++) out += chars[(size_t)i];
      return Value::text(out);
    }
    fail("E_TYPE", "drop 需要数组或文本", "drop needs ARRAY or TEXT", line);
  });
  // ---- 0.2.7 standard library additions ----
  reg("take_last", [](const Args& a, int line) {
    needArgs(a, 2, 2, "take_last", line);
    double x = num(a[1], "take_last", line);
    if (x < 0 || x != std::floor(x))
      fail("E_MATH", "take_last 个数须为非负整数", "take_last count must be a non-negative integer", line);
    int64_t count = (int64_t)x;
    if (a[0].type == Value::Array) {
      int64_t n = std::min(count, (int64_t)a[0].arr->size());
      auto out = std::make_shared<std::vector<Value>>(a[0].arr->end() - n, a[0].arr->end());
      return Value::array(out);
    }
    if (a[0].type == Value::Text) {
      auto chars = utf8Chars(a[0].s);
      int64_t n = std::min(count, (int64_t)chars.size());
      std::string out;
      for (int64_t i = (int64_t)chars.size() - n; i < (int64_t)chars.size(); i++) out += chars[(size_t)i];
      return Value::text(out);
    }
    fail("E_TYPE", "take_last 需要数组或文本", "take_last needs ARRAY or TEXT", line);
  });
  reg("drop_last", [](const Args& a, int line) {
    needArgs(a, 2, 2, "drop_last", line);
    double x = num(a[1], "drop_last", line);
    if (x < 0 || x != std::floor(x))
      fail("E_MATH", "drop_last 个数须为非负整数", "drop_last count must be a non-negative integer", line);
    int64_t count = (int64_t)x;
    if (a[0].type == Value::Array) {
      int64_t n = std::min(count, (int64_t)a[0].arr->size());
      auto out = std::make_shared<std::vector<Value>>(a[0].arr->begin(), a[0].arr->end() - n);
      return Value::array(out);
    }
    if (a[0].type == Value::Text) {
      auto chars = utf8Chars(a[0].s);
      int64_t n = std::min(count, (int64_t)chars.size());
      std::string out;
      for (int64_t i = 0; i < (int64_t)chars.size() - n; i++) out += chars[(size_t)i];
      return Value::text(out);
    }
    fail("E_TYPE", "drop_last 需要数组或文本", "drop_last needs ARRAY or TEXT", line);
  });
  reg("intersperse", [](const Args& a, int line) {
    needArgs(a, 2, 2, "intersperse", line);
    if (a[0].type == Value::Array) {
      auto out = std::make_shared<std::vector<Value>>();
      for (size_t i = 0; i < a[0].arr->size(); i++) {
        if (i > 0) out->push_back(a[1]);
        out->push_back((*a[0].arr)[i]);
      }
      return Value::array(out);
    }
    if (a[0].type == Value::Text) {
      std::string sep = text(a[1]);
      auto chars = utf8Chars(a[0].s);
      std::string out;
      for (size_t i = 0; i < chars.size(); i++) {
        if (i > 0) out += sep;
        out += chars[i];
      }
      return Value::text(out);
    }
    fail("E_TYPE", "intersperse 需要数组或文本", "intersperse needs ARRAY or TEXT", line);
  });
  // ---- 0.2.8 standard library additions ----
  reg("enumerate", [](const Args& a, int line) {
    needArgs(a, 1, 1, "enumerate", line);
    auto out = std::make_shared<std::vector<Value>>();
    auto pushPair = [&](int64_t i, const Value& v) {
      auto pair = std::make_shared<std::vector<Value>>();
      pair->push_back(Value::integer(i));
      pair->push_back(v);
      out->push_back(Value::array(pair));
    };
    if (a[0].type == Value::Array) {
      for (size_t i = 0; i < a[0].arr->size(); i++) pushPair((int64_t)i, (*a[0].arr)[i]);
      return Value::array(out);
    }
    if (a[0].type == Value::Text) {
      auto chars = utf8Chars(a[0].s);
      for (size_t i = 0; i < chars.size(); i++) pushPair((int64_t)i, Value::text(chars[i]));
      return Value::array(out);
    }
    fail("E_TYPE", "enumerate 需要数组或文本", "enumerate needs ARRAY or TEXT", line);
  });
  reg("pairwise", [](const Args& a, int line) {
    needArgs(a, 1, 1, "pairwise", line);
    auto out = std::make_shared<std::vector<Value>>();
    auto pushPair = [&](const Value& x, const Value& y) {
      auto pair = std::make_shared<std::vector<Value>>();
      pair->push_back(x);
      pair->push_back(y);
      out->push_back(Value::array(pair));
    };
    if (a[0].type == Value::Array) {
      for (size_t i = 1; i < a[0].arr->size(); i++) pushPair((*a[0].arr)[i-1], (*a[0].arr)[i]);
      return Value::array(out);
    }
    if (a[0].type == Value::Text) {
      auto chars = utf8Chars(a[0].s);
      for (size_t i = 1; i < chars.size(); i++) pushPair(Value::text(chars[i-1]), Value::text(chars[i]));
      return Value::array(out);
    }
    fail("E_TYPE", "pairwise 需要数组或文本", "pairwise needs ARRAY or TEXT", line);
  });
  reg("replicate", [](const Args& a, int line) {
    needArgs(a, 2, 2, "replicate", line);
    double x = num(a[0], "replicate", line);
    if (x < 0 || x != std::floor(x) || x > 1000000)
      fail("E_MATH", "replicate 个数须为 0 到 1000000 的整数", "replicate count must be an integer from 0 to 1000000", line);
    auto out = std::make_shared<std::vector<Value>>((size_t)x, a[1]);
    return Value::array(out);
  });
  reg("ai_generate", [](const Args& a, int line) {
    needArgs(a, 1, 1, "ai_generate", line);
    return aiInstruction("GENERATE", text(a[0]), "", "", line);
  });
}

}  // namespace aicl
