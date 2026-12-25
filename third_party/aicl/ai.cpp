#include "aicl.hpp"
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <fstream>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <direct.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <sys/stat.h>
#include <netdb.h>
#include <unistd.h>
#endif

namespace aicl {
namespace {

void makeDirs(const std::string& path) {
  std::string cur;
  for (size_t i = 0; i < path.size(); i++) {
    cur += path[i];
    if (path[i] == '/' || path[i] == '\\') {
#ifdef _WIN32
      _mkdir(cur.c_str());
#else
      mkdir(cur.c_str(), 0700);
#endif
    }
  }
#ifdef _WIN32
  _mkdir(path.c_str());
#else
  mkdir(path.c_str(), 0700);
#endif
}
std::string envOr(const char* name, const std::string& fallback) {
  const char* v = std::getenv(name);
  return v && *v ? v : fallback;
}
int64_t nowEpoch() {
  return (int64_t)std::chrono::duration_cast<std::chrono::seconds>(
      std::chrono::system_clock::now().time_since_epoch()).count();
}
std::string urlEncode(const std::string& s) {
  std::string o;
  for (unsigned char c : s) {
    if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') o += (char)c;
    else { char b[4]; std::snprintf(b, sizeof b, "%%%02X", c); o += b; }
  }
  return o;
}
struct Url { bool https; std::string host; int port; std::string path; };
Url parseUrl(const std::string& url, int line) {
  Url u;
  size_t p = url.find("://");
  if (p == std::string::npos)
    fail("E_NETWORK", "URL 无效: " + url, "invalid URL: " + url, line);
  std::string scheme = lowerAscii(url.substr(0, p));
  u.https = scheme == "https";
  if (!u.https && scheme != "http")
    fail("E_NETWORK", "只支持 http/https URL: " + url, "only http/https URLs: " + url, line);
  std::string rest = url.substr(p + 3);
  size_t slash = rest.find('/');
  std::string hostport = slash == std::string::npos ? rest : rest.substr(0, slash);
  u.path = slash == std::string::npos ? "/" : rest.substr(slash);
  size_t colon = hostport.find_last_of(':');
  if (colon != std::string::npos && hostport.find(']') == std::string::npos) {
    u.host = hostport.substr(0, colon);
    u.port = std::stoi(hostport.substr(colon + 1));
  } else {
    u.host = hostport;
    u.port = u.https ? 443 : 80;
  }
  return u;
}

// Plain-HTTP client (local model services, localhost mocks, NETWORK GET http).
struct HttpResult { int status; std::string body; };
HttpResult httpPlain(const std::string& method, const std::string& url,
                     const std::string& body, const std::string& contentType, int line) {
  Url u = parseUrl(url, line);
#ifdef _WIN32
  static bool wsaInit = []() { WSADATA d; return WSAStartup(MAKEWORD(2, 2), &d) == 0; }();
  (void)wsaInit;
#endif
  struct addrinfo hints{}, *res = nullptr;
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_family = AF_UNSPEC;
  std::string portStr = std::to_string(u.port);
  if (getaddrinfo(u.host.c_str(), portStr.c_str(), &hints, &res) != 0)
    fail("E_NETWORK", "无法解析主机: " + u.host, "cannot resolve host: " + u.host, line);
  int sock = -1;
  for (auto* rp = res; rp; rp = rp->ai_next) {
    sock = (int)socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
    if (sock < 0) continue;
#ifdef _WIN32
    DWORD timeout = 120000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof timeout);
    setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, (const char*)&timeout, sizeof timeout);
#else
    struct timeval tv{120, 0};
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
#endif
    if (connect(sock, rp->ai_addr, (int)rp->ai_addrlen) == 0) break;
#ifdef _WIN32
    closesocket(sock);
#else
    close(sock);
#endif
    sock = -1;
  }
  freeaddrinfo(res);
  if (sock < 0)
    fail("E_NETWORK", "无法连接 " + u.host + ":" + portStr + "（服务未启动？）",
         "cannot connect to " + u.host + ":" + portStr + " (service not running?)", line);
  std::string req = method + " " + u.path + " HTTP/1.1\r\nHost: " + u.host +
                    "\r\nUser-Agent: AICL/" + VERSION + "\r\nConnection: close\r\n";
  if (!body.empty() || method == "POST") {
    req += "Content-Type: " + contentType + "\r\nContent-Length: " +
           std::to_string(body.size()) + "\r\n";
  }
  req += "\r\n" + body;
  size_t sent = 0;
  while (sent < req.size()) {
    int n = (int)send(sock, req.data() + sent, (int)(req.size() - sent), 0);
    if (n <= 0) break;
    sent += (size_t)n;
  }
  std::string resp;
  char buf[8192];
  while (true) {
    int n = (int)recv(sock, buf, sizeof buf, 0);
    if (n <= 0) break;
    resp.append(buf, (size_t)n);
    if (resp.size() > 64 * 1024 * 1024) break;
  }
#ifdef _WIN32
  closesocket(sock);
#else
  close(sock);
#endif
  size_t headEnd = resp.find("\r\n\r\n");
  if (headEnd == std::string::npos)
    fail("E_NETWORK", "HTTP 响应无效", "invalid HTTP response", line);
  std::string head = resp.substr(0, headEnd);
  std::string rbody = resp.substr(headEnd + 4);
  int status = 0;
  std::sscanf(head.c_str(), "HTTP/%*s %d", &status);
  std::string headLow = lowerAscii(head);
  if (headLow.find("transfer-encoding: chunked") != std::string::npos) {
    std::string decoded;
    size_t i = 0;
    while (i < rbody.size()) {
      size_t crlf = rbody.find("\r\n", i);
      if (crlf == std::string::npos) break;
      long chunkSize = std::strtol(rbody.substr(i, crlf - i).c_str(), nullptr, 16);
      if (chunkSize <= 0) break;
      decoded += rbody.substr(crlf + 2, (size_t)chunkSize);
      i = crlf + 2 + (size_t)chunkSize + 2;
    }
    rbody = decoded;
  }
  return {status, rbody};
}

// HTTPS via system curl (Windows 10+ ships curl.exe; Linux system curl).
// Request body and Authorization header go through temp files in ~/.aicl/tmp
// (deleted immediately after), never through command-line arguments.
HttpResult httpCurl(const std::string& method, const std::string& url,
                    const std::string& body, const std::string& bearerKey, int line) {
  std::string tmpDir = joinPath(aiclHome(), "tmp");
  makeDirs(tmpDir);
  std::string stamp = std::to_string(nowEpoch()) + "_" +
                      sha256Hex(url + std::to_string(nowEpoch())).substr(0, 8);
  std::string bodyFile = joinPath(tmpDir, "body_" + stamp + ".json");
  std::string cfgFile = joinPath(tmpDir, "curl_" + stamp + ".cfg");
  std::string respFile = joinPath(tmpDir, "resp_" + stamp + ".txt");
  std::string cfg = "silent\nshow-error\nmax-time = 60\n";
  cfg += "request = \"" + method + "\"\n";
  cfg += "header = \"Content-Type: application/json\"\n";
  if (!bearerKey.empty()) cfg += "header = \"Authorization: Bearer " + bearerKey + "\"\n";
  // curl config treats backslash as escape: use forward slashes in paths
  auto fwd = [](std::string p) { for (auto& c : p) if (c == '\\') c = '/'; return p; };
  if (method == "POST") cfg += "data-binary = \"@" + fwd(bodyFile) + "\"\n";
  cfg += "output = \"" + fwd(respFile) + "\"\n";
  cfg += "write-out = \"%{http_code}\"\n";
  cfg += "url = \"" + url + "\"\n";
  writeFileBytes(bodyFile, body);
  writeFileBytes(cfgFile, cfg);
  std::string cmd = "curl -K \"" + cfgFile + "\" 2>&1";
  std::string out;
  FILE* pipe =
#ifdef _WIN32
      _popen(cmd.c_str(), "r");
#else
      popen(cmd.c_str(), "r");
#endif
  if (!pipe) {
    std::remove(bodyFile.c_str()); std::remove(cfgFile.c_str());
    fail("E_NETWORK", "无法启动系统 curl（HTTPS 需要 curl，Windows 10+ 自带）",
         "cannot start system curl (HTTPS needs curl; Windows 10+ ships it)", line);
  }
  char buf[4096];
  while (std::fgets(buf, sizeof buf, pipe)) out += buf;
  int rc =
#ifdef _WIN32
      _pclose(pipe);
#else
      pclose(pipe);
#endif
  bool ok = false;
  std::string rbody = readFileBytes(respFile, ok);
  std::remove(bodyFile.c_str());
  std::remove(cfgFile.c_str());
  std::remove(respFile.c_str());
  int status = 0;
  // write-out code is the trailing 3 digits of stdout
  std::string t = trim(out);
  if (t.size() >= 3) {
    std::string tail = t.substr(t.size() - 3);
    if (std::isdigit((unsigned char)tail[0])) status = std::stoi(tail);
  }
  if (rc != 0 && status == 0)
    fail("E_NETWORK", "curl 请求失败: " + trim(out).substr(0, 300),
         "curl request failed: " + trim(out).substr(0, 300), line);
  return {status, rbody};
}
HttpResult httpRequest(const std::string& method, const std::string& url,
                       const std::string& body, const std::string& bearerKey, int line) {
  Url u = parseUrl(url, line);
  if (u.https) return httpCurl(method, url, body, bearerKey, line);
  // plain HTTP: Authorization only sent to localhost (never leak key in clear)
  bool local = u.host == "127.0.0.1" || u.host == "localhost" || u.host == "::1";
  if (!bearerKey.empty() && !local) {
    // Non-local plain HTTP with a key: still go through curl so the header
    // handling is identical, but warn via error? No: refuse to send key clear.
    fail("E_SECURITY", "拒绝通过明文 HTTP 向非本地地址发送 API Key，请使用 https 地址",
         "refusing to send API key over plain HTTP to a non-local host; use https", line);
  }
  // socket client does not add Authorization; localhost mocks don't need it.
  // For a localhost OpenAI-compatible server that checks the key, use curl.
  if (!bearerKey.empty() && local) return httpCurl(method, url, body, bearerKey, line);
  return httpPlain(method, url, body, "application/json", line);
}

struct IntensityParams { int maxTokens; double temperature; int promptBudgetChars; int breakthroughAttempts; };
IntensityParams intensityParams(const std::string& level) {
  if (level == "LOW") return {512, 0.3, 4000, 1};
  if (level == "MEDIUM") return {1024, 0.5, 12000, 2};
  if (level == "ULTRA") return {4096, 0.7, 60000, 4};
  if (level == "MAX") return {8192, 0.8, 120000, 5};
  return {2048, 0.6, 30000, 3};  // HIGH default
}
std::string systemPrompt(const std::string& kind, const std::string& lang) {
  std::string base = lang == "en"
      ? "You are the AI core of the AICL programming language. "
        "Distinguish exact calculation, numerical approximation, AI speculation and unverified claims. "
        "Never claim to break physical, model, provider or hardware limits."
      : "你是 AICL 编程语言的 AI 核心。必须区分精确计算、数值近似、AI 推测与未验证结论；"
        "不得宣称突破物理算力、模型、服务商或硬件限制。";
  if (kind == "SOLVE") base += lang == "en" ? " Solve step by step and give the final answer." : " 逐步求解并给出最终答案。";
  if (kind == "PROVE") base += lang == "en" ? " Give a rigorous proof; mark any unproven step." : " 给出严格证明；未证明的步骤必须标明。";
  if (kind == "VERIFY") base += lang == "en" ? " Independently verify; state PASS/FAIL with reasons." : " 独立验证，给出通过/不通过及理由。";
  if (kind == "OPTIMIZE") base += lang == "en" ? " Optimize and explain the trade-offs." : " 给出优化方案并说明取舍。";
  if (kind == "DISCOVER") base += lang == "en" ? " Explore possibilities; label speculation clearly." : " 探索可能性，推测必须明确标注。";
  if (kind == "GENERATE") base += lang == "en"
      ? " Output only AICL source code (.aijs/.aicl syntax), no explanation."
      : " 只输出 AICL 源码（.aijs/.aicl 语法），不要解释。";
  return base;
}
std::string compressPrompt(const std::string& prompt, int budgetChars) {
  if ((int)prompt.size() <= budgetChars) return prompt;
  size_t head = (size_t)(budgetChars * 0.6), tail = (size_t)(budgetChars * 0.3);
  return prompt.substr(0, head) +
         "\n...[上下文压缩：中间部分已省略 / context compressed: middle omitted]...\n" +
         prompt.substr(prompt.size() - tail);
}
void logStats(const std::string& kind, const std::string& backend, const std::string& model,
              const std::string& intensity, int inTok, int outTok, double cost,
              bool cached, bool ok) {
  makeDirs(aiclHome());
  std::string path = joinPath(aiclHome(), "stats.aiclog");
  std::ofstream out(path, std::ios::app);
  if (!out) return;
  out << "{\"ts\":" << nowEpoch() << ",\"kind\":\"" << kind << "\",\"backend\":\"" << backend
      << "\",\"model\":\"" << jsonEscape(model) << "\",\"intensity\":\"" << intensity
      << "\",\"in\":" << inTok << ",\"out\":" << outTok << ",\"cost\":" << cost
      << ",\"cached\":" << (cached ? "true" : "false") << ",\"ok\":" << (ok ? "true" : "false")
      << "}\n";
}
struct AiAnswer { std::string text; int inTok = 0, outTok = 0; std::string model; };
AiAnswer callBackend(const AiConfig& cfg, const std::string& backend, const std::string& kind,
                     const std::string& prompt, const std::string& intensity, int line) {
  auto params = intensityParams(intensity);
  std::string lang = g_rt ? g_rt->lang : "zh";
  std::string fullPrompt = compressPrompt(prompt, params.promptBudgetChars);
  if (backend == "API" || backend == "LOCAL_L") {
    std::string base = backend == "API" ? cfg.apiBase : cfg.localLBase;
    std::string model = backend == "API" ? cfg.model : cfg.localLModel;
    if (backend == "LOCAL_L" && base.empty() && !cfg.localLCommand.empty()) {
      // Independent local inference backend via command protocol:
      // prompt on stdin (redirected from temp file), answer on stdout.
      std::string tmpDir = joinPath(aiclHome(), "tmp");
      makeDirs(tmpDir);
      std::string stamp = std::to_string(nowEpoch()) + "_" + sha256Hex(prompt).substr(0, 8);
      std::string inFile = joinPath(tmpDir, "prompt_" + stamp + ".txt");
      std::string outFile = joinPath(tmpDir, "answer_" + stamp + ".txt");
      writeFileBytes(inFile, systemPrompt(kind, lang) + "\n\n" + fullPrompt);
      std::string cmd = cfg.localLCommand + " < \"" + inFile + "\" > \"" + outFile + "\"";
      int rc = std::system(cmd.c_str());
      bool ok = false;
      std::string answer = readFileBytes(outFile, ok);
      std::remove(inFile.c_str());
      std::remove(outFile.c_str());
      if (rc != 0 || !ok || trim(answer).empty())
        fail("E_AI_BACKEND", "LOCAL_L 本地推理命令失败（退出码 " + std::to_string(rc) +
             "），请检查 local_l_command 配置",
             "LOCAL_L local inference command failed (exit " + std::to_string(rc) + ")", line);
      return {trim(answer), estimateTokens(fullPrompt), estimateTokens(answer), "LOCAL_L:" + cfg.localLCommand};
    }
    if (base.empty())
      fail("E_AI_BACKEND", "LOCAL_L 未配置：请设置 local_l_base 或 local_l_command（aicl config set ...）",
           "LOCAL_L not configured: set local_l_base or local_l_command", line);
    std::string key;
    if (backend == "API") {
      const char* k = std::getenv(cfg.apiKeyEnv.c_str());
      key = (g_rt && !g_rt->apiKey.empty()) ? g_rt->apiKey : (k ? k : "");
      if (key.empty())
        fail("E_AI_KEY", "未找到 API Key：请设置环境变量 " + cfg.apiKeyEnv +
             "（密钥不存入配置文件）。基础语言功能不需要 Key。",
             "API key not found: set environment variable " + cfg.apiKeyEnv +
             " (keys are never stored in config files)", line);
    }
    std::string url = base;
    if (url.find("/chat/completions") == std::string::npos) {
      if (!url.empty() && url.back() == '/') url.pop_back();
      url += "/chat/completions";
    }
    std::string body = "{\"model\":\"" + jsonEscape(model) + "\",\"messages\":["
        "{\"role\":\"system\",\"content\":\"" + jsonEscape(systemPrompt(kind, lang)) + "\"},"
        "{\"role\":\"user\",\"content\":\"" + jsonEscape(fullPrompt) + "\"}],"
        "\"temperature\":" + std::to_string(params.temperature) +
        ",\"max_tokens\":" + std::to_string(params.maxTokens) + "}";
    HttpResult r = httpRequest("POST", url, body, key, line);
    if (r.status < 200 || r.status >= 300)
      fail("E_AI_BACKEND", "AI API 返回 HTTP " + std::to_string(r.status) + ": " + r.body.substr(0, 300),
           "AI API returned HTTP " + std::to_string(r.status) + ": " + r.body.substr(0, 300), line);
    Value j = jsonParse(r.body, line);
    AiAnswer ans;
    ans.model = model;
    ans.inTok = estimateTokens(fullPrompt);
    if (j.type == Value::Object) {
      if (auto* choices = objFind(j.obj, "choices");
          choices && choices->type == Value::Array && !choices->arr->empty()) {
        Value first = (*choices->arr)[0];
        if (first.type == Value::Object) {
          if (auto* msg = objFind(first.obj, "message"); msg && msg->type == Value::Object) {
            if (auto* content = objFind(msg->obj, "content"); content)
              ans.text = content->display();
          }
        }
      }
      if (auto* usage = objFind(j.obj, "usage"); usage && usage->type == Value::Object) {
        if (auto* p = objFind(usage->obj, "prompt_tokens"); p) ans.inTok = (int)p->asDouble();
        if (auto* p = objFind(usage->obj, "completion_tokens"); p) ans.outTok = (int)p->asDouble();
      }
    }
    if (ans.text.empty())
      fail("E_AI_BACKEND", "AI API 响应中没有内容: " + r.body.substr(0, 300),
           "AI API response has no content", line);
    if (ans.outTok == 0) ans.outTok = estimateTokens(ans.text);
    return ans;
  }
  if (backend == "LOCAL_O") {
    if (cfg.localOProtocol == "openai") {
      AiConfig copy = cfg;
      copy.localLBase = cfg.localOBase;
      copy.localLModel = cfg.localOModel;
      copy.localLCommand = "";
      return callBackend(copy, "LOCAL_L", kind, prompt, intensity, line);
    }
    std::string base = cfg.localOBase;
    if (!base.empty() && base.back() == '/') base.pop_back();
    std::string body = "{\"model\":\"" + jsonEscape(cfg.localOModel) + "\",\"prompt\":\"" +
        jsonEscape(systemPrompt(kind, lang) + "\n\n" + fullPrompt) +
        "\",\"stream\":false,\"options\":{\"temperature\":" +
        std::to_string(params.temperature) + ",\"num_predict\":" +
        std::to_string(params.maxTokens) + "}}";
    HttpResult r;
    try {
      r = httpRequest("POST", base + "/api/generate", body, "", line);
    } catch (Error& e) {
      if (e.code == "E_NETWORK")
        fail("E_AI_BACKEND", "LOCAL_O 本地模型服务不可达（" + base +
             "）。请先启动本地模型服务（如 Ollama），或改用 API 后端。",
             "LOCAL_O local model service unreachable (" + base + ")", line);
      throw;
    }
    if (r.status < 200 || r.status >= 300)
      fail("E_AI_BACKEND", "LOCAL_O 返回 HTTP " + std::to_string(r.status) + ": " + r.body.substr(0, 300),
           "LOCAL_O returned HTTP " + std::to_string(r.status), line);
    Value j = jsonParse(r.body, line);
    AiAnswer ans;
    ans.model = cfg.localOModel;
    ans.inTok = estimateTokens(fullPrompt);
    if (j.type == Value::Object) {
      if (auto* resp = objFind(j.obj, "response"); resp) ans.text = resp->display();
      if (auto* p = objFind(j.obj, "prompt_eval_count"); p) ans.inTok = (int)p->asDouble();
      if (auto* p = objFind(j.obj, "eval_count"); p) ans.outTok = (int)p->asDouble();
    }
    if (ans.text.empty())
      fail("E_AI_BACKEND", "LOCAL_O 响应中没有内容", "LOCAL_O response has no content", line);
    if (ans.outTok == 0) ans.outTok = estimateTokens(ans.text);
    return ans;
  }
  fail("E_AI_BACKEND", "未知 AI 后端: " + backend, "unknown AI backend: " + backend, line);
}

}  // namespace

std::string aiclHome() {
  std::string h = envOr("AICL_HOME", "");
  if (!h.empty()) return h;
#ifdef _WIN32
  std::string home = envOr("USERPROFILE", ".");
#else
  std::string home = envOr("HOME", ".");
#endif
  return joinPath(home, ".aicl");
}
std::string configPath() {
  std::string p = envOr("AICL_CONFIG", "");
  if (!p.empty()) return p;
  if (fileExists("aicl.aicmodel")) return "aicl.aicmodel";
  return joinPath(aiclHome(), "config.aicmodel");
}
AiConfig loadConfig() {
  AiConfig cfg;
  std::string path = configPath();
  bool ok = false;
  std::string data = readFileBytes(path, ok);
  if (!ok || trim(data).empty()) return cfg;
  Value j;
  try { j = jsonParse(data); } catch (...) { return cfg; }
  if (j.type != Value::Object) return cfg;
  auto getS = [&](const char* key, std::string& field) {
    if (auto* p = objFind(j.obj, key); p && p->type == Value::Text) field = p->s;
  };
  auto getD = [&](const char* key, double& field) {
    if (auto* p = objFind(j.obj, key); p && p->isNumber()) field = p->asDouble();
  };
  getS("backend", cfg.backend);
  getS("api_base", cfg.apiBase);
  getS("model", cfg.model);
  getS("api_key_env", cfg.apiKeyEnv);
  getS("local_o_base", cfg.localOBase);
  getS("local_o_model", cfg.localOModel);
  getS("local_o_protocol", cfg.localOProtocol);
  getS("local_l_base", cfg.localLBase);
  getS("local_l_model", cfg.localLModel);
  getS("local_l_command", cfg.localLCommand);
  getS("intensity", cfg.intensity);
  getS("search_url", cfg.searchUrl);
  getD("price_in_per_1k", cfg.priceInPer1k);
  getD("price_out_per_1k", cfg.priceOutPer1k);
  return cfg;
}
void saveConfigValue(const std::string& key, const std::string& value) {
  if (key == "api_key" || key == "key" || key == "apikey")
    fail("E_SECURITY", ".aicmodel 不存明文密钥；请设置环境变量（默认 AICL_API_KEY），"
         "或用 api_key_env 改环境变量名",
         ".aicmodel never stores plaintext keys; use an environment variable");
  std::string path = configPath();
  makeDirs(dirOf(path));
  Value j = Value::object(std::make_shared<std::vector<std::pair<std::string, Value>>>());
  bool ok = false;
  std::string data = readFileBytes(path, ok);
  if (ok && !trim(data).empty()) {
    try { Value parsed = jsonParse(data); if (parsed.type == Value::Object) j = parsed; }
    catch (...) {}
  }
  if (key == "price_in_per_1k" || key == "price_out_per_1k") {
    try { objSet(j.obj, key, Value::real(std::stod(value))); }
    catch (...) { fail("E_CONFIG", "价格需要数字", "price needs a number"); }
  } else objSet(j.obj, key, Value::text(value));
  if (!writeFileBytes(path, jsonStringify(j) + "\n"))
    fail("E_FILE", "无法写入配置: " + path, "cannot write config: " + path);
}
int estimateTokens(const std::string& text) {
  double est = 0;
  for (size_t i = 0; i < text.size();) {
    unsigned char c = text[i];
    if (c < 0x80) { est += 0.25; i++; }
    else { est += 0.7; i += c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; }
  }
  return std::max(1, (int)std::ceil(est));
}

Value aiInstruction(const std::string& kind, const std::string& prompt,
                    const std::string& intensityIn, const std::string& backendIn, int line) {
  AiConfig cfg = loadConfig();
  if (g_rt && !g_rt->apiBase.empty()) cfg.apiBase = g_rt->apiBase;
  if (g_rt && !g_rt->model.empty()) cfg.model = g_rt->model;
  std::string intensity = !intensityIn.empty() ? intensityIn
                          : (g_rt && !g_rt->intensity.empty() ? g_rt->intensity : cfg.intensity);
  if (intensity.empty()) intensity = "HIGH";
  std::string backend = !backendIn.empty() ? backendIn
                        : (g_rt && !g_rt->backend.empty() ? g_rt->backend : cfg.backend);
  if (backend.empty()) backend = "API";
  // Local-first fallback: API chosen but no key, LOCAL_O configured -> use local.
  if (backend == "API" && backendIn.empty()) {
    const char* k = std::getenv(cfg.apiKeyEnv.c_str());
    if ((!k || !*k) && !(g_rt && !g_rt->apiKey.empty()) && !cfg.localOBase.empty() && cfg.backend == "LOCAL_O")
      backend = "LOCAL_O";
  }
  std::string lang = g_rt ? g_rt->lang : "zh";
  std::string label = lang == "en" ? "[AI speculation · unverified]\n"
                                   : "[AI 推测 · 未验证]\n";

  if (kind == "BREAKTHROUGH") {
    // Deep exploration: multiple strategies, larger budget, independent
    // verification, failed-path recording, controlled retry (SPEC §3.3).
    // It does not break physical/model/provider/hardware limits.
    int attempts = intensityParams(intensity).breakthroughAttempts;
    static const char* strategiesZh[] = {
        "直接求解", "换一种完全不同的方法求解", "先分解子问题再逐个解决",
        "从反面/极端情况入手分析", "寻找类比问题并迁移解法"};
    static const char* strategiesEn[] = {
        "solve directly", "use a completely different method",
        "decompose into sub-problems first", "analyze from extremes/counterexamples",
        "find an analogous problem and transfer the solution"};
    std::vector<std::string> answers, failures;
    int totalIn = 0, totalOut = 0;
    for (int i = 0; i < attempts; i++) {
      std::string strat = lang == "en" ? strategiesEn[i % 5] : strategiesZh[i % 5];
      std::string p = prompt + (lang == "en" ? "\nStrategy: " : "\n策略：") + strat;
      try {
        AiAnswer a = callBackend(cfg, backend, "SOLVE", p, intensity, line);
        answers.push_back(a.text);
        totalIn += a.inTok; totalOut += a.outTok;
      } catch (Error& e) {
        failures.push_back(strat + ": " + e.code + " " + e.zh);
        logStats("BREAKTHROUGH_ATTEMPT", backend, "", intensity, 0, 0, 0, false, false);
        if (answers.empty() && i == attempts - 1) throw;
      }
    }
    std::string verifyPrompt = prompt + (lang == "en" ? "\nCandidate solutions:\n" : "\n候选解法：\n");
    for (size_t i = 0; i < answers.size(); i++)
      verifyPrompt += "\n--- " + std::to_string(i + 1) + " ---\n" + answers[i];
    verifyPrompt += lang == "en"
        ? "\nIndependently verify each candidate, pick the most reliable, and state remaining uncertainty."
        : "\n独立验证每个候选解，选出最可靠的，并说明剩余不确定性。";
    AiAnswer v = callBackend(cfg, backend, "VERIFY", verifyPrompt, intensity, line);
    totalIn += v.inTok; totalOut += v.outTok;
    double cost = totalIn / 1000.0 * cfg.priceInPer1k + totalOut / 1000.0 * cfg.priceOutPer1k;
    logStats(kind, backend, v.model, intensity, totalIn, totalOut, cost, false, true);
    std::string out = label;
    out += lang == "en" ? "BREAKTHROUGH deep exploration (" : "BREAKTHROUGH 深度探索（";
    out += std::to_string(answers.size()) + (lang == "en" ? " approaches, " : " 种解法，");
    out += std::to_string(failures.size()) + (lang == "en" ? " failed paths recorded)\n" : " 条失败路径已记录）\n");
    for (size_t i = 0; i < answers.size(); i++)
      out += "\n--- " + std::to_string(i + 1) + " ---\n" + answers[i] + "\n";
    if (!failures.empty()) {
      out += lang == "en" ? "\nFailed paths:\n" : "\n失败路径：\n";
      for (auto& f : failures) out += "- " + f + "\n";
    }
    out += lang == "en" ? "\nIndependent verification:\n" : "\n独立验证：\n";
    out += v.text;
    return Value::text(out);
  }

  // cache (Token Economy: avoid duplicate requests)
  std::string modelName = backend == "API" ? cfg.model
                          : backend == "LOCAL_O" ? cfg.localOModel : cfg.localLModel;
  std::string cacheKey = sha256Hex(backend + "|" + modelName + "|" + intensity + "|" + kind + "|" + prompt);
  std::string cacheDir = joinPath(aiclHome(), "cache");
  std::string cacheFile = joinPath(cacheDir, cacheKey + ".json");
  {
    bool ok = false;
    std::string cached = readFileBytes(cacheFile, ok);
    if (ok && !cached.empty()) {
      try {
        Value j = jsonParse(cached);
        if (j.type == Value::Object) {
          if (auto* ans = objFind(j.obj, "answer"); ans) {
            logStats(kind, backend, modelName, intensity, 0, 0, 0, true, true);
            return Value::text(label + ans->display());
          }
        }
      } catch (...) {}
    }
  }
  AiAnswer a;
  try {
    a = callBackend(cfg, backend, kind, prompt, intensity, line);
  } catch (...) {
    logStats(kind, backend, modelName, intensity, 0, 0, 0, false, false);
    throw;
  }
  double cost = a.inTok / 1000.0 * cfg.priceInPer1k + a.outTok / 1000.0 * cfg.priceOutPer1k;
  logStats(kind, backend, a.model, intensity, a.inTok, a.outTok, cost, false, true);
  makeDirs(cacheDir);
  auto cacheObj = std::make_shared<std::vector<std::pair<std::string, Value>>>();
  objSet(cacheObj, "answer", Value::text(a.text));
  objSet(cacheObj, "model", Value::text(a.model));
  objSet(cacheObj, "ts", Value::integer(nowEpoch()));
  writeFileBytes(cacheFile, jsonStringify(Value::object(cacheObj)));
  return Value::text(label + a.text);
}

Value networkOp(const std::string& op, const std::vector<Value>& args, int line) {
  if (op == "ON") { if (g_rt) g_rt->networkOn = true; return Value::boolean(true); }
  if (op == "OFF") { if (g_rt) g_rt->networkOn = false; return Value::boolean(false); }
  if (!g_rt || !g_rt->networkOn)
    fail("E_NETWORK_PERMISSION",
         "网络默认关闭。先执行 NETWORK ON 才能使用 NETWORK " + op + "（权限独立管理）",
         "network is off by default. Run NETWORK ON before NETWORK " + op, line);
  if (op == "GET" || op == "SEARCH") {
    std::string url = args[0].display();
    if (op == "SEARCH") {
      AiConfig cfg = loadConfig();
      std::string tmpl = cfg.searchUrl.empty()
          ? "https://html.duckduckgo.com/html/?q={q}" : cfg.searchUrl;
      size_t p = tmpl.find("{q}");
      url = p == std::string::npos ? tmpl + urlEncode(url)
                                   : tmpl.substr(0, p) + urlEncode(url) + tmpl.substr(p + 3);
    }
    HttpResult r = httpRequest("GET", url, "", "", line);
    if (r.status < 200 || r.status >= 300)
      fail("E_NETWORK", "NETWORK " + op + " 返回 HTTP " + std::to_string(r.status),
           "NETWORK " + op + " returned HTTP " + std::to_string(r.status), line);
    return Value::text(r.body);
  }
  if (op == "POST") {
    HttpResult r = httpRequest("POST", args[0].display(), args[1].display(), "", line);
    if (r.status < 200 || r.status >= 300)
      fail("E_NETWORK", "NETWORK POST 返回 HTTP " + std::to_string(r.status) + ": " + r.body.substr(0, 200),
           "NETWORK POST returned HTTP " + std::to_string(r.status), line);
    return Value::text(r.body);
  }
  if (op == "DOWNLOAD") {
    HttpResult r = httpRequest("GET", args[0].display(), "", "", line);
    if (r.status < 200 || r.status >= 300)
      fail("E_NETWORK", "NETWORK DOWNLOAD 返回 HTTP " + std::to_string(r.status),
           "NETWORK DOWNLOAD returned HTTP " + std::to_string(r.status), line);
    if (!writeFileBytes(args[1].display(), r.body))
      fail("E_FILE", "无法写入下载文件: " + args[1].display(), "cannot write downloaded file", line);
    return Value::text(args[1].display());
  }
  fail("E_NETWORK", "未知 NETWORK 操作: " + op, "unknown NETWORK operation: " + op, line);
}

std::string statsReport() {
  std::string path = joinPath(aiclHome(), "stats.aiclog");
  bool ok = false;
  std::string data = readFileBytes(path, ok);
  std::string lang = g_rt ? g_rt->lang : "zh";
  if (!ok || trim(data).empty())
    return lang == "en" ? "No AI usage recorded yet.\n" : "尚无 AI 使用记录。\n";
  long long calls = 0, cached = 0, failed = 0, inTok = 0, outTok = 0;
  double cost = 0;
  size_t i = 0;
  while (i < data.size()) {
    size_t nl = data.find('\n', i);
    std::string line = trim(data.substr(i, nl == std::string::npos ? std::string::npos : nl - i));
    i = nl == std::string::npos ? data.size() : nl + 1;
    if (line.empty()) continue;
    try {
      Value j = jsonParse(line);
      if (j.type != Value::Object) continue;
      calls++;
      if (auto* p = objFind(j.obj, "cached"); p && p->truthy()) cached++;
      if (auto* p = objFind(j.obj, "ok"); p && !p->truthy()) failed++;
      if (auto* p = objFind(j.obj, "in"); p) inTok += (long long)p->asDouble();
      if (auto* p = objFind(j.obj, "out"); p) outTok += (long long)p->asDouble();
      if (auto* p = objFind(j.obj, "cost"); p) cost += p->asDouble();
    } catch (...) {}
  }
  char buf[512];
  if (lang == "en")
    std::snprintf(buf, sizeof buf,
        "AI calls: %lld (cached %lld, failed %lld)\nInput tokens: %lld\nOutput tokens: %lld\nEstimated cost: %.6f (per configured prices; 0 if unset)\nLog: %s\n",
        calls, cached, failed, inTok, outTok, cost, path.c_str());
  else
    std::snprintf(buf, sizeof buf,
        "AI 调用：%lld 次（缓存命中 %lld，失败 %lld）\n输入 token：%lld\n输出 token：%lld\n估算费用：%.6f（按配置单价；未配置为 0）\n日志：%s\n",
        calls, cached, failed, inTok, outTok, cost, path.c_str());
  return buf;
}

}  // namespace aicl
