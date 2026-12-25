// bionic 兼容层：zig 用 glibc 头编对象，libc++/引擎会引用少数 glibc 专有符号，
// bionic libc.so 没有这些。在主 .so 里自实现，链接时优先于 stub 解析。
// 其余未定义符号（malloc/pthread_*/fopen 等）由 Android 真 libc.so/libm.so 提供。
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <cctype>

// glibc ctype 表：__ctype_b_loc() 返回指向 384 项表的中间（索引 -128..255）
namespace {
unsigned short g_ctype_b[384];
int g_ctype_lower[384];
int g_ctype_upper[384];
struct CtypeInit {
  CtypeInit() {
    // glibc _ISbit 枚举位（与 <ctype.h> 的 __isctype 掩码一致）
    enum { U = 0x0100, L = 0x0200, A = 0x0400, D = 0x0800, X = 0x1000,
           S = 0x2000, P = 0x4000, G = 0x8000, B = 0x0001, C = 0x0002,
           N = 0x0004, T = 0x0008 };
    for (int i = 0; i < 384; i++) {
      int c = i - 128;
      g_ctype_lower[i] = c;
      g_ctype_upper[i] = c;
      unsigned short f = 0;
      if (c >= 0 && c < 256) {
        if (c >= 'A' && c <= 'Z') { f |= U | A | G | T; g_ctype_lower[i] = c + 32; }
        if (c >= 'a' && c <= 'z') { f |= L | A | G | T; g_ctype_upper[i] = c - 32; }
        if (c >= '0' && c <= '9') f |= D | G | T | X;
        if ((c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')) f |= X;
        if (c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' || c == '\r') f |= S;
        if (c == ' ' || c == '\t') f |= B;
        if (c < 32 || c == 127) f |= C;
        if (c > 32 && c < 127 && !(f & (A | D))) f |= P | G | T;
        if (c == ' ') f |= G;
      }
      g_ctype_b[i] = f;
    }
  }
} g_ctype_init;
}  // namespace
extern "C" const unsigned short** __ctype_b_loc() {
  static const unsigned short* p = g_ctype_b + 128;
  return &p;
}
extern "C" const int** __ctype_tolower_loc() {
  static const int* p = g_ctype_lower + 128;
  return &p;
}
extern "C" const int** __ctype_toupper_loc() {
  static const int* p = g_ctype_upper + 128;
  return &p;
}
// bionic 是 __errno()，glibc 头编出的代码找 __errno_location。
// 注意：与 bionic 内部 errno 不是同一存储，perror 文案可能不准，功能无碍。
extern "C" int* __errno_location() {
  static thread_local int e = 0;
  return &e;
}
// bionic 低 API 没有的几个（minSdk 24）
extern "C" void* aligned_alloc(size_t alignment, size_t size) {
  void* p = nullptr;
  if (posix_memalign(&p, alignment < sizeof(void*) ? sizeof(void*) : alignment,
                     size) != 0)
    return nullptr;
  return p;
}
extern "C" void* reallocarray(void* ptr, size_t nmemb, size_t size) {
  if (size && nmemb > (size_t)-1 / size) return nullptr;
  return realloc(ptr, nmemb * size);
}
extern "C" void explicit_bzero(void* s, size_t n) {
  volatile unsigned char* p = (volatile unsigned char*)s;
  while (n--) *p++ = 0;
}
