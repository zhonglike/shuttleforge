// Shuttleforge beach video offline frame renderer (2026-12-25).
//
// Renders the 16 s seamless-loop beach scene (tools/beach_video_gen.py)
// frame by frame through OpenGL EGL surfaceless (Mesa llvmpipe SOFTWARE
// on this VM -- proves shader/loop correctness, not real-GPU speed).
// The owner-Mac WebGPU->Metal page is the real-time/top-tier route; this
// offline path is the 720p loop sample + frame-by-frame top-tier option.
//
// Build: g++ -std=c++20 -O1 -Wall -Wextra tools/beach_video_render.cpp
//          -lEGL -lGL -o /tmp/beach_video_render
// Usage: beach_video_render <shader_dir> <W> <H> <frames> <fps>
//          [--steps M L] [--ppm <out_dir>]   (default: raw RGB24 to stdout)
// Frame i renders t = i/fps (loop wraps at 16 s in-shader design).
// Timing/progress goes to stderr; stdout stays pure rawvideo for ffmpeg.

#include <EGL/egl.h>
#include <EGL/eglext.h>
#define GL_GLEXT_PROTOTYPES 1
#include <GL/gl.h>
#include <GL/glext.h>

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace {
std::string read_file(const std::string& path) {
  FILE* f = std::fopen(path.c_str(), "rb");
  if (!f) { std::fprintf(stderr, "cannot open %s\n", path.c_str()); std::exit(2); }
  std::fseek(f, 0, SEEK_END);
  long n = std::ftell(f);
  std::fseek(f, 0, SEEK_SET);
  std::string buf(static_cast<size_t>(n), '\0');
  if (std::fread(buf.data(), 1, buf.size(), f) != buf.size()) std::exit(2);
  std::fclose(f);
  return buf;
}
double now_ms() {
  return std::chrono::duration<double, std::milli>(
      std::chrono::steady_clock::now().time_since_epoch()).count();
}
GLuint compile_gl(GLenum type, const std::string& src, const char* what) {
  const char* c = src.c_str();
  GLuint sh = glCreateShader(type);
  glShaderSource(sh, 1, &c, nullptr);
  glCompileShader(sh);
  GLint ok = 0;
  glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[8192];
    glGetShaderInfoLog(sh, sizeof(log), nullptr, log);
    std::fprintf(stderr, "[beach] %s compile fail: %s\n", what, log);
    std::exit(1);
  }
  return sh;
}
std::string replace_steps(std::string s, int march, int light) {
  auto sub = [&](const std::string& from, const std::string& to) {
    size_t pos = s.find(from);
    if (pos == std::string::npos) {
      std::fprintf(stderr, "[beach] steps anchor missing: %s\n", from.c_str());
      std::exit(2);
    }
    s.replace(pos, from.size(), to);
  };
  sub("const int MARCH_STEPS = 64;",
      "const int MARCH_STEPS = " + std::to_string(march) + ";");
  sub("const int LIGHT_STEPS = 10;",
      "const int LIGHT_STEPS = " + std::to_string(light) + ";");
  return s;
}
}  // namespace

int main(int argc, char** argv) {
  if (argc < 6) {
    std::fprintf(stderr,
        "usage: %s <shader_dir> <W> <H> <frames> <fps> "
        "[--steps M L] [--ppm <out_dir>] [--t0 <sec>]\n", argv[0]);
    return 2;
  }
  std::string dir = argv[1];
  int W = std::atoi(argv[2]), H = std::atoi(argv[3]);
  int frames = std::atoi(argv[4]);
  double fps = std::atof(argv[5]);
  int march = 64, light = 10;
  std::string ppm_dir;
  double t0 = 0.0;
  for (int i = 6; i < argc; i++) {
    if (!std::strcmp(argv[i], "--steps") && i + 2 < argc) {
      march = std::atoi(argv[++i]);
      light = std::atoi(argv[++i]);
    } else if (!std::strcmp(argv[i], "--ppm") && i + 1 < argc) {
      ppm_dir = argv[++i];
    } else if (!std::strcmp(argv[i], "--t0") && i + 1 < argc) {
      t0 = std::atof(argv[++i]);
    }
  }

  PFNEGLGETPLATFORMDISPLAYEXTPROC get_platform =
      (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress(
          "eglGetPlatformDisplayEXT");
  EGLDisplay dpy = EGL_NO_DISPLAY;
  if (get_platform)
    dpy = get_platform(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY,
                       nullptr);
  if (dpy == EGL_NO_DISPLAY) dpy = eglGetDisplay(EGL_DEFAULT_DISPLAY);
  if (dpy == EGL_NO_DISPLAY || !eglInitialize(dpy, nullptr, nullptr) ||
      !eglBindAPI(EGL_OPENGL_API)) {
    std::fprintf(stderr, "[beach] EGL init failed err=0x%x\n", eglGetError());
    return 1;
  }
  EGLint cfg_attrs[] = {EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
                        EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
                        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8,
                        EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_NONE};
  EGLConfig cfg;
  EGLint ncfg = 0;
  if (!eglChooseConfig(dpy, cfg_attrs, &cfg, 1, &ncfg) || ncfg == 0) {
    std::fprintf(stderr, "[beach] no EGL config\n");
    return 1;
  }
  EGLint ctx_attrs[] = {EGL_CONTEXT_MAJOR_VERSION, 3,
                        EGL_CONTEXT_MINOR_VERSION, 3,
                        EGL_CONTEXT_OPENGL_PROFILE_MASK,
                        EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT, EGL_NONE};
  EGLContext ctx = eglCreateContext(dpy, cfg, EGL_NO_CONTEXT, ctx_attrs);
  if (ctx == EGL_NO_CONTEXT ||
      !eglMakeCurrent(dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, ctx)) {
    std::fprintf(stderr, "[beach] context failed\n");
    return 1;
  }
  std::fprintf(stderr, "[beach] GL_VERSION=%s GL_RENDERER=%s %dx%d frames=%d "
                       "fps=%.3g steps=%d/%d t0=%.3f\n",
               glGetString(GL_VERSION), glGetString(GL_RENDERER), W, H,
               frames, fps, march, light, t0);

  std::string vert = read_file(dir + "/beach_scene_opengl.vert");
  std::string frag = replace_steps(
      read_file(dir + "/beach_scene_opengl.frag"), march, light);
  double tc = now_ms();
  GLuint prog = glCreateProgram();
  glAttachShader(prog, compile_gl(GL_VERTEX_SHADER, vert, "vert"));
  glAttachShader(prog, compile_gl(GL_FRAGMENT_SHADER, frag, "frag"));
  glLinkProgram(prog);
  GLint ok = 0;
  glGetProgramiv(prog, GL_LINK_STATUS, &ok);
  if (!ok) {
    char log[8192];
    glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
    std::fprintf(stderr, "[beach] link fail: %s\n", log);
    return 1;
  }
  std::fprintf(stderr, "[beach] shader compile+link %.1f ms\n", now_ms() - tc);

  GLuint tex = 0, fbo = 0, vao = 0;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, W, H, 0, GL_RGBA,
               GL_UNSIGNED_BYTE, nullptr);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                         GL_TEXTURE_2D, tex, 0);
  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
    std::fprintf(stderr, "[beach] FBO incomplete\n");
    return 1;
  }
  glGenVertexArrays(1, &vao);
  glBindVertexArray(vao);
  glViewport(0, 0, W, H);
  glUseProgram(prog);
  GLint loc_time = glGetUniformLocation(prog, "u_time");
  GLint loc_res = glGetUniformLocation(prog, "u_res");
  if (loc_time < 0 || loc_res < 0) {
    std::fprintf(stderr, "[beach] uniforms missing time=%d res=%d\n",
                 loc_time, loc_res);
    return 1;
  }
  glUniform2f(loc_res, (float)W, (float)H);

  std::vector<uint8_t> pixels((size_t)W * H * 4);
  std::vector<uint8_t> rgb((size_t)W * H * 3);
  double total_ms = 0, min_ms = 1e18, max_ms = 0;
  for (int i = 0; i < frames; i++) {
    double t = t0 + i / fps;
    glUniform1f(loc_time, (float)t);
    double s = now_ms();
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    glFinish();
    double ms = now_ms() - s;
    total_ms += ms;
    if (ms < min_ms) min_ms = ms;
    if (ms > max_ms) max_ms = ms;
    // Flip rows (GL bottom-left origin) and drop alpha.
    for (int y = 0; y < H; y++) {
      const uint8_t* src = &pixels[(size_t)(H - 1 - y) * W * 4];
      uint8_t* dst = &rgb[(size_t)y * W * 3];
      for (int x = 0; x < W; x++) {
        dst[x * 3 + 0] = src[x * 4 + 0];
        dst[x * 3 + 1] = src[x * 4 + 1];
        dst[x * 3 + 2] = src[x * 4 + 2];
      }
    }
    if (!ppm_dir.empty()) {
      char path[1024];
      std::snprintf(path, sizeof(path), "%s/frame_%04d.ppm",
                    ppm_dir.c_str(), i);
      FILE* f = std::fopen(path, "wb");
      if (!f) { std::fprintf(stderr, "cannot write %s\n", path); return 1; }
      std::fprintf(f, "P6\n%d %d\n255\n", W, H);
      std::fwrite(rgb.data(), 1, rgb.size(), f);
      std::fclose(f);
    } else {
      if (std::fwrite(rgb.data(), 1, rgb.size(), stdout) != rgb.size()) {
        std::fprintf(stderr, "[beach] stdout write failed at frame %d\n", i);
        return 1;
      }
      std::fflush(stdout);
    }
    if (i % 24 == 0 || i == frames - 1)
      std::fprintf(stderr, "[beach] frame %d/%d t=%.3f %.0f ms\n",
                   i + 1, frames, t, ms);
  }
  std::fprintf(stderr,
      "[beach] done frames=%d avg_ms=%.1f min_ms=%.1f max_ms=%.1f "
      "total_s=%.2f\n",
      frames, total_ms / frames, min_ms, max_ms, total_ms / 1000.0);
  eglMakeCurrent(dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
  eglDestroyContext(dpy, ctx);
  eglTerminate(dpy);
  return 0;
}
