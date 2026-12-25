#include "aicl.hpp"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <unistd.h>
#endif

namespace aicl {

std::string Error::render(const std::string& lang) const {
  std::ostringstream o;
  if (!file.empty()) o << file << ":";
  if (line > 0) o << line << ":" << col << ": ";
  o << code << " " << (lang == "en" ? en : zh);
  if (lang != "en" && !en.empty()) o << " (" << en << ")";
  if (lang == "en" && !zh.empty()) o << " (" << zh << ")";
  return o.str();
}

std::string Value::display() const {
  switch (type) {
    case Null: return "NULL";
    case Bool: return b ? "TRUE" : "FALSE";
    case Int: return std::to_string(i);
    case Float: {
      if (std::isnan(f)) return "NaN";
      if (std::isinf(f)) return f > 0 ? "Infinity" : "-Infinity";
      char buf[64];
      if (f == std::floor(f) && std::fabs(f) < 1e15) std::snprintf(buf, sizeof buf, "%.1f", f);
      else std::snprintf(buf, sizeof buf, "%.10g", f);
      return buf;
    }
    case Text: return s;
    case Array: {
      std::string o = "[";
      for (size_t k = 0; k < arr->size(); k++) { if (k) o += ", "; o += (*arr)[k].repr(); }
      return o + "]";
    }
    case Object: {
      std::string o = "{";
      for (size_t k = 0; k < obj->size(); k++) {
        if (k) o += ", ";
        o += (*obj)[k].first + ": " + (*obj)[k].second.repr();
      }
      return o + "}";
    }
    case Function: return "<FUNCTION " + fn->name + ">";
    case Builtin: return "<FUNCTION " + builtin->name + ">";
  }
  return "?";
}
std::string Value::repr() const {
  if (type == Text) return "\"" + jsonEscape(s) + "\"";
  return display();
}

std::string readFileBytes(const std::string& path, bool& ok) {
  std::ifstream in(path, std::ios::binary);
  if (!in) { ok = false; return ""; }
  std::ostringstream ss; ss << in.rdbuf();
  ok = true; return ss.str();
}
bool writeFileBytes(const std::string& path, const std::string& data) {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  if (!out) return false;
  out << data;
  return (bool)out;
}
bool fileExists(const std::string& path) {
  struct stat st; return ::stat(path.c_str(), &st) == 0;
}
std::string dirOf(const std::string& path) {
  size_t p = path.find_last_of("/\\");
  return p == std::string::npos ? "." : (p == 0 ? path.substr(0, 1) : path.substr(0, p));
}
std::string baseOf(const std::string& path) {
  size_t p = path.find_last_of("/\\");
  return p == std::string::npos ? path : path.substr(p + 1);
}
std::string extOf(const std::string& path) {
  std::string b = baseOf(path);
  size_t p = b.find_last_of('.');
  return p == std::string::npos ? "" : lowerAscii(b.substr(p));
}
std::string joinPath(const std::string& a, const std::string& b) {
  if (b.empty()) return a;
  if (b[0] == '/' || (b.size() > 2 && b[1] == ':')) return b;
  if (a.empty() || a == ".") return b;
  char last = a.back();
  return a + (last == '/' || last == '\\' ? "" : "/") + b;
}
std::string trim(const std::string& s) {
  size_t a = s.find_first_not_of(" \t\r\n");
  if (a == std::string::npos) return "";
  size_t b = s.find_last_not_of(" \t\r\n");
  return s.substr(a, b - a + 1);
}
std::string lowerAscii(std::string s) {
  for (auto& c : s) if (c >= 'A' && c <= 'Z') c += 32;
  return s;
}
std::string jsonEscape(const std::string& s) {
  std::string o;
  for (unsigned char c : s) {
    switch (c) {
      case '"': o += "\\\""; break;
      case '\\': o += "\\\\"; break;
      case '\n': o += "\\n"; break;
      case '\r': o += "\\r"; break;
      case '\t': o += "\\t"; break;
      default:
        if (c < 0x20) { char b[8]; std::snprintf(b, sizeof b, "\\u%04x", c); o += b; }
        else o += (char)c;
    }
  }
  return o;
}
std::string jsonStringify(const Value& v) {
  switch (v.type) {
    case Value::Null: return "null";
    case Value::Bool: return v.b ? "true" : "false";
    case Value::Int: return std::to_string(v.i);
    case Value::Float: return v.display();
    case Value::Text: return "\"" + jsonEscape(v.s) + "\"";
    case Value::Array: {
      std::string o = "[";
      for (size_t k = 0; k < v.arr->size(); k++) { if (k) o += ","; o += jsonStringify((*v.arr)[k]); }
      return o + "]";
    }
    case Value::Object: {
      std::string o = "{";
      for (size_t k = 0; k < v.obj->size(); k++) {
        if (k) o += ",";
        o += "\"" + jsonEscape((*v.obj)[k].first) + "\":" + jsonStringify((*v.obj)[k].second);
      }
      return o + "}";
    }
    default: return "\"" + jsonEscape(v.display()) + "\"";
  }
}

// Minimal JSON parser (config files, API responses, .aicdata).
struct JsonP {
  const char* p; const char* end; int line;
  void ws() { while (p < end && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) p++; }
  [[noreturn]] void bad() { fail("E_JSON", "JSON 解析失败", "JSON parse error", line); }
  Value value() {
    ws(); if (p >= end) bad();
    if (*p == '{') {
      p++; auto o = std::make_shared<std::vector<std::pair<std::string, Value>>>();
      ws(); if (p < end && *p == '}') { p++; return Value::object(o); }
      while (true) {
        ws(); std::string k = str(); ws();
        if (p >= end || *p != ':') bad(); p++;
        objSet(o, k, value()); ws();
        if (p < end && *p == ',') { p++; continue; }
        if (p < end && *p == '}') { p++; break; }
        bad();
      }
      return Value::object(o);
    }
    if (*p == '[') {
      p++; auto a = std::make_shared<std::vector<Value>>();
      ws(); if (p < end && *p == ']') { p++; return Value::array(a); }
      while (true) {
        a->push_back(value()); ws();
        if (p < end && *p == ',') { p++; continue; }
        if (p < end && *p == ']') { p++; break; }
        bad();
      }
      return Value::array(a);
    }
    if (*p == '"') return Value::text(str());
    if (end - p >= 4 && std::strncmp(p, "true", 4) == 0) { p += 4; return Value::boolean(true); }
    if (end - p >= 5 && std::strncmp(p, "false", 5) == 0) { p += 5; return Value::boolean(false); }
    if (end - p >= 4 && std::strncmp(p, "null", 4) == 0) { p += 4; return Value::null(); }
    const char* s = p;
    if (p < end && (*p == '-' || *p == '+')) p++;
    bool isFloat = false;
    while (p < end && (std::isdigit((unsigned char)*p) || *p == '.' || *p == 'e' || *p == 'E' || *p == '+' || *p == '-')) {
      if (*p == '.' || *p == 'e' || *p == 'E') isFloat = true;
      p++;
    }
    if (p == s) bad();
    std::string num(s, p);
    try { return isFloat ? Value::real(std::stod(num)) : Value::integer(std::stoll(num)); }
    catch (...) { bad(); }
  }
  std::string str() {
    if (p >= end || *p != '"') bad();
    p++; std::string o;
    while (p < end && *p != '"') {
      if (*p == '\\' && p + 1 < end) {
        p++;
        switch (*p) {
          case 'n': o += '\n'; break; case 't': o += '\t'; break;
          case 'r': o += '\r'; break; case 'b': o += '\b'; break;
          case 'f': o += '\f'; break; case '/': o += '/'; break;
          case '\\': o += '\\'; break; case '"': o += '"'; break;
          case 'u': {
            if (p + 4 >= end) bad();
            unsigned cp = (unsigned)std::stoul(std::string(p + 1, p + 5), nullptr, 16);
            p += 4;
            if (cp >= 0xD800 && cp <= 0xDBFF && p + 6 < end && p[1] == '\\' && p[2] == 'u') {
              unsigned lo = (unsigned)std::stoul(std::string(p + 3, p + 7), nullptr, 16);
              if (lo >= 0xDC00 && lo <= 0xDFFF) { cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00); p += 6; }
            }
            if (cp < 0x80) o += (char)cp;
            else if (cp < 0x800) { o += (char)(0xC0 | (cp >> 6)); o += (char)(0x80 | (cp & 63)); }
            else if (cp < 0x10000) { o += (char)(0xE0 | (cp >> 12)); o += (char)(0x80 | ((cp >> 6) & 63)); o += (char)(0x80 | (cp & 63)); }
            else { o += (char)(0xF0 | (cp >> 18)); o += (char)(0x80 | ((cp >> 12) & 63)); o += (char)(0x80 | ((cp >> 6) & 63)); o += (char)(0x80 | (cp & 63)); }
            break;
          }
          default: o += *p; break;
        }
        p++;
      } else { o += *p; p++; }
    }
    if (p >= end) bad();
    p++; return o;
  }
};
Value jsonParse(const std::string& text, int line) {
  JsonP jp{text.data(), text.data() + text.size(), line};
  return jp.value();
}

// SHA-256 (cache keys; small self-contained implementation)
std::string sha256Hex(const std::string& data) {
  static const uint32_t K[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
  uint32_t h[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
  std::string msg = data;
  uint64_t bits = (uint64_t)data.size() * 8;
  msg += (char)0x80;
  while (msg.size() % 64 != 56) msg += (char)0;
  for (int i = 7; i >= 0; i--) msg += (char)(bits >> (i * 8));
  auto rotr = [](uint32_t x, int n) { return (x >> n) | (x << (32 - n)); };
  for (size_t off = 0; off < msg.size(); off += 64) {
    uint32_t w[64];
    for (int i = 0; i < 16; i++)
      w[i] = ((uint8_t)msg[off+i*4] << 24) | ((uint8_t)msg[off+i*4+1] << 16) |
             ((uint8_t)msg[off+i*4+2] << 8) | (uint8_t)msg[off+i*4+3];
    for (int i = 16; i < 64; i++) {
      uint32_t s0 = rotr(w[i-15],7) ^ rotr(w[i-15],18) ^ (w[i-15] >> 3);
      uint32_t s1 = rotr(w[i-2],17) ^ rotr(w[i-2],19) ^ (w[i-2] >> 10);
      w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
    for (int i = 0; i < 64; i++) {
      uint32_t S1 = rotr(e,6) ^ rotr(e,11) ^ rotr(e,25);
      uint32_t ch = (e & f) ^ (~e & g);
      uint32_t t1 = hh + S1 + ch + K[i] + w[i];
      uint32_t S0 = rotr(a,2) ^ rotr(a,13) ^ rotr(a,22);
      uint32_t mj = (a & b) ^ (a & c) ^ (b & c);
      uint32_t t2 = S0 + mj;
      hh=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
    }
    h[0]+=a; h[1]+=b; h[2]+=c; h[3]+=d; h[4]+=e; h[5]+=f; h[6]+=g; h[7]+=hh;
  }
  char buf[65];
  for (int i = 0; i < 8; i++) std::snprintf(buf + i * 8, 9, "%08x", h[i]);
  return std::string(buf, 64);
}

}  // namespace aicl
