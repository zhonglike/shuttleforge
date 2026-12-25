// Shuttleforge-cut-1224bC - Android 入口（NativeActivity + EGL/GLES3）
// 无 NDK 头文件依赖：ANativeActivity/AInputEvent/EGL 全部自声明 + dlopen/dlsym，
// 这样 zig aarch64 对象 + bionic stub 链接路线能走通（见 build_apk.sh）。
// 资产：APK assets/ 里放 assets/ 树 + assets_list.txt，首次启动解压到
// internalDataPath 后 chdir 过去，引擎相对路径加载不变。
// 触摸：左 40% 摇杆（joy_x/joy_y），右半屏拖动 look，轻点 click+swing，
//       双指点按 btn_jump，长按右半屏 btn_act。键盘/聊天/对讲 Android 版未接。
// 音频：未接（OpenSL/AAudio 待做），引擎 audio_mix 无输出端。
#include "../src/engine.h"
#include "../src/gl.h"
#include <cstdio>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <cmath>
#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include <mutex>
#include <dlfcn.h>
#include <unistd.h>
#include <sys/stat.h>
#include <limits.h>

// ---------- Android NDK 类型（自声明，布局与 android/native_activity.h 一致） ----------
struct AAssetManager; struct AAsset; struct AInputQueue; struct AInputEvent;
struct ANativeWindow; struct ALooper;
struct ANativeActivity;
struct ANativeActivityCallbacks {
  void (*onStart)(ANativeActivity*);
  void (*onResume)(ANativeActivity*);
  void* (*onSaveInstanceState)(ANativeActivity*, size_t*);
  void (*onPause)(ANativeActivity*);
  void (*onStop)(ANativeActivity*);
  void (*onDestroy)(ANativeActivity*);
  void (*onWindowFocusChanged)(ANativeActivity*, int);
  void (*onNativeWindowCreated)(ANativeActivity*, ANativeWindow*);
  void (*onNativeWindowResized)(ANativeActivity*, ANativeWindow*);
  void (*onNativeWindowRedrawNeeded)(ANativeActivity*, ANativeWindow*);
  void (*onNativeWindowDestroyed)(ANativeActivity*, ANativeWindow*);
  void (*onInputQueueCreated)(ANativeActivity*, AInputQueue*);
  void (*onInputQueueDestroyed)(ANativeActivity*, AInputQueue*);
  void (*onContentRectChanged)(ANativeActivity*, const void*);
  void (*onConfigurationChanged)(ANativeActivity*);
  void (*onLowMemory)(ANativeActivity*);
};
struct ANativeActivity {
  ANativeActivityCallbacks* callbacks;
  void* vm;          // JavaVM*
  void* env;         // JNIEnv*
  void* clazz;       // jobject
  const char* internalDataPath;
  const char* externalDataPath;
  int32_t sdkVersion;
  void* instance;
  AAssetManager* assetManager;
  const char* obbPath;
};

// libandroid.so 函数（dlsym）
typedef AAsset* (*PFN_AAssetManager_open)(AAssetManager*, const char*, int);
typedef int (*PFN_AAsset_read)(AAsset*, void*, size_t);
typedef void (*PFN_AAsset_close)(AAsset*);
typedef long (*PFN_AAsset_getLength)(AAsset*);
typedef int32_t (*PFN_ANativeWindow_getWidth)(ANativeWindow*);
typedef int32_t (*PFN_ANativeWindow_getHeight)(ANativeWindow*);
typedef int32_t (*PFN_ANativeWindow_setBuffersGeometry)(ANativeWindow*, int32_t, int32_t, int32_t);
typedef int (*PFN_AInputQueue_getEvent)(AInputQueue*, AInputEvent**);
typedef int32_t (*PFN_AInputQueue_preDispatchEvent)(AInputQueue*, AInputEvent*);
typedef void (*PFN_AInputQueue_finishEvent)(AInputQueue*, AInputEvent*, int);
typedef int32_t (*PFN_AInputEvent_getType)(const AInputEvent*);
typedef int32_t (*PFN_AMotionEvent_getAction)(const AInputEvent*);
typedef size_t (*PFN_AMotionEvent_getPointerCount)(const AInputEvent*);
typedef float (*PFN_AMotionEvent_getX)(const AInputEvent*, size_t);
typedef float (*PFN_AMotionEvent_getY)(const AInputEvent*, size_t);
typedef int32_t (*PFN_AMotionEvent_getPointerId)(const AInputEvent*, size_t);
static PFN_AAssetManager_open pAAssetManager_open;
static PFN_AAsset_read pAAsset_read;
static PFN_AAsset_close pAAsset_close;
static PFN_ANativeWindow_getWidth pWinW;
static PFN_ANativeWindow_getHeight pWinH;
static PFN_ANativeWindow_setBuffersGeometry pWinGeom;
static PFN_AInputQueue_getEvent pIQGet;
static PFN_AInputQueue_preDispatchEvent pIQPre;
static PFN_AInputQueue_finishEvent pIQFinish;
static PFN_AInputEvent_getType pEvType;
static PFN_AMotionEvent_getAction pMotAction;
static PFN_AMotionEvent_getPointerCount pMotCount;
static PFN_AMotionEvent_getX pMotX;
static PFN_AMotionEvent_getY pMotY;
static PFN_AMotionEvent_getPointerId pMotId;

// ---------- EGL（dlopen libEGL.so） ----------
typedef void* EGLDisplay; typedef void* EGLSurface; typedef void* EGLContext;
typedef void* EGLConfig; typedef unsigned int EGLenum; typedef int EGLint;
typedef unsigned int EGLBoolean;
#define EGL_DEFAULT_DISPLAY ((void*)0)
#define EGL_NO_CONTEXT ((void*)0)
#define EGL_NO_SURFACE ((void*)0)
#define EGL_SURFACE_TYPE 0x3033
#define EGL_WINDOW_BIT 0x0004
#define EGL_RENDERABLE_TYPE 0x3040
#define EGL_OPENGL_ES3_BIT 0x0040
#define EGL_RED_SIZE 0x3024
#define EGL_GREEN_SIZE 0x3023
#define EGL_BLUE_SIZE 0x3022
#define EGL_ALPHA_SIZE 0x3021
#define EGL_DEPTH_SIZE 0x3025
#define EGL_NONE 0x3038
#define EGL_CONTEXT_CLIENT_VERSION 0x3098
#define EGL_NATIVE_VISUAL_ID 0x302E
typedef EGLDisplay (*PFN_eglGetDisplay)(void*);
typedef EGLBoolean (*PFN_eglInitialize)(EGLDisplay, EGLint*, EGLint*);
typedef EGLBoolean (*PFN_eglChooseConfig)(EGLDisplay, const EGLint*, EGLConfig*, EGLint, EGLint*);
typedef EGLBoolean (*PFN_eglGetConfigAttrib)(EGLDisplay, EGLConfig, EGLint, EGLint*);
typedef EGLSurface (*PFN_eglCreateWindowSurface)(EGLDisplay, EGLConfig, ANativeWindow*, const EGLint*);
typedef EGLContext (*PFN_eglCreateContext)(EGLDisplay, EGLConfig, EGLContext, const EGLint*);
typedef EGLBoolean (*PFN_eglMakeCurrent)(EGLDisplay, EGLSurface, EGLSurface, EGLContext);
typedef EGLBoolean (*PFN_eglSwapBuffers)(EGLDisplay, EGLSurface);
typedef EGLBoolean (*PFN_eglDestroySurface)(EGLDisplay, EGLSurface);
typedef EGLBoolean (*PFN_eglDestroyContext)(EGLDisplay, EGLContext);
typedef EGLBoolean (*PFN_eglTerminate)(EGLDisplay);
static PFN_eglGetDisplay peglGetDisplay;
static PFN_eglInitialize peglInitialize;
static PFN_eglChooseConfig peglChooseConfig;
static PFN_eglGetConfigAttrib peglGetConfigAttrib;
static PFN_eglCreateWindowSurface peglCreateWindowSurface;
static PFN_eglCreateContext peglCreateContext;
static PFN_eglMakeCurrent peglMakeCurrent;
static PFN_eglSwapBuffers peglSwapBuffers;
static PFN_eglDestroySurface peglDestroySurface;
static PFN_eglDestroyContext peglDestroyContext;
static PFN_eglTerminate peglTerminate;
static void* g_gles = nullptr;
static void dummy_gl_fn() {}

static double now_s() {
  timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec + ts.tv_nsec * 1e-9;
}
static void logf_(const char* fmt, ...) {
  // 无 liblog 依赖：写 stderr（logcat 里 tag=libc/DEBUG 可见性有限）+ 文件
  va_list ap; va_start(ap, fmt);
  vfprintf(stderr, fmt, ap);
  va_end(ap);
  fflush(stderr);
}

// ---------- 资产解压 ----------
static bool mkdirs_for(const std::string& path) {
  std::string cur;
  for (size_t i = 0; i < path.size(); i++) {
    cur += path[i];
    if (path[i] == '/' && cur.size() > 1) mkdir(cur.c_str(), 0755);
  }
  return true;
}
static bool extract_one(AAssetManager* am, const std::string& rel) {
  struct stat st;
  if (stat(rel.c_str(), &st) == 0 && st.st_size > 0) return true;  // 已解压
  AAsset* a = pAAssetManager_open(am, rel.c_str(), 0 /*AASSET_MODE_BUFFER*/);
  if (!a) { logf_("[android] asset missing %s\n", rel.c_str()); return false; }
  mkdirs_for(rel);
  FILE* f = fopen(rel.c_str(), "wb");
  if (!f) { pAAsset_close(a); return false; }
  char buf[65536]; int n;
  while ((n = pAAsset_read(a, buf, sizeof(buf))) > 0) fwrite(buf, 1, n, f);
  fclose(f); pAAsset_close(a);
  return true;
}
static void extract_assets(ANativeActivity* act) {
  if (!act->internalDataPath) return;
  chdir(act->internalDataPath);
  struct stat st;
  if (stat("assets/.extracted", &st) == 0) return;
  AAsset* list = pAAssetManager_open(act->assetManager, "assets_list.txt", 0);
  if (!list) { logf_("[android] no assets_list.txt\n"); return; }
  std::string text; char buf[8192]; int n;
  while ((n = pAAsset_read(list, buf, sizeof(buf))) > 0) text.append(buf, n);
  pAAsset_close(list);
  int ok = 0, total = 0;
  size_t pos = 0;
  while (pos < text.size()) {
    size_t eol = text.find('\n', pos);
    std::string line = text.substr(pos, eol == std::string::npos ? eol : eol - pos);
    pos = (eol == std::string::npos) ? text.size() : eol + 1;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.empty()) continue;
    total++;
    if (extract_one(act->assetManager, line)) ok++;
  }
  logf_("[android] assets extracted %d/%d\n", ok, total);
  mkdirs_for("assets/.extracted");
  FILE* f = fopen("assets/.extracted", "w");
  if (f) { fprintf(f, "%d/%d\n", ok, total); fclose(f); }
}

// ---------- 输入状态 ----------
struct TouchState {
  std::mutex mu;
  Input in;
  // 摇杆指针
  int joy_id = -1; float joy_ox = 0, joy_oy = 0;
  // 视角指针
  int look_id = -1; float look_lx = 0, look_ly = 0;
  double look_down_t = 0; float look_down_x = 0, look_down_y = 0;
  int screen_w = 1280;
};
static TouchState g_touch;
enum { AMOTION_ACTION_DOWN = 0, AMOTION_ACTION_UP = 1, AMOTION_ACTION_MOVE = 2,
       AMOTION_ACTION_CANCEL = 3, AMOTION_ACTION_POINTER_DOWN = 5,
       AMOTION_ACTION_POINTER_UP = 6 };
#define AMOTION_ACTION_MASK 0xff
#define AMOTION_ACTION_POINTER_INDEX_SHIFT 8
#define AINPUT_EVENT_TYPE_MOTION 2

static void handle_motion(AInputEvent* ev) {
  int32_t action = pMotAction(ev);
  int32_t act = action & AMOTION_ACTION_MASK;
  int idx = (action >> AMOTION_ACTION_POINTER_INDEX_SHIFT) & 0xff;
  size_t count = pMotCount(ev);
  std::lock_guard<std::mutex> lk(g_touch.mu);
  Input& in = g_touch.in;
  in.touch_active = true;
  if (act == AMOTION_ACTION_DOWN || act == AMOTION_ACTION_POINTER_DOWN) {
    if ((int)idx >= (int)count) return;
    int id = pMotId(ev, idx);
    float x = pMotX(ev, idx), y = pMotY(ev, idx);
    if (x < g_touch.screen_w * 0.4f && g_touch.joy_id < 0) {
      g_touch.joy_id = id; g_touch.joy_ox = x; g_touch.joy_oy = y;
      in.joy_x = in.joy_y = 0;
    } else if (g_touch.look_id < 0) {
      g_touch.look_id = id; g_touch.look_lx = x; g_touch.look_ly = y;
      g_touch.look_down_t = now_s();
      g_touch.look_down_x = x; g_touch.look_down_y = y;
    } else {
      in.btn_jump = true;  // 第三指：跳
    }
  } else if (act == AMOTION_ACTION_MOVE) {
    for (size_t i = 0; i < count; i++) {
      int id = pMotId(ev, i);
      float x = pMotX(ev, i), y = pMotY(ev, i);
      if (id == g_touch.joy_id) {
        float dx = (x - g_touch.joy_ox) / 90.0f;
        float dy = (y - g_touch.joy_oy) / 90.0f;
        float m = sqrtf(dx * dx + dy * dy);
        if (m > 1) { dx /= m; dy /= m; }
        in.joy_x = dx; in.joy_y = dy;
      } else if (id == g_touch.look_id) {
        in.look_dx += (x - g_touch.look_lx) * 1.6f;
        in.look_dy += (y - g_touch.look_ly) * 1.6f;
        g_touch.look_lx = x; g_touch.look_ly = y;
        if (now_s() - g_touch.look_down_t > 0.45f) in.btn_act = true;  // 长按=互动/砍
      }
    }
  } else if (act == AMOTION_ACTION_UP || act == AMOTION_ACTION_POINTER_UP ||
             act == AMOTION_ACTION_CANCEL) {
    if ((int)idx < (int)count) {
      int id = pMotId(ev, idx);
      float x = pMotX(ev, idx), y = pMotY(ev, idx);
      if (id == g_touch.joy_id) {
        g_touch.joy_id = -1; in.joy_x = in.joy_y = 0;
      } else if (id == g_touch.look_id) {
        double dt = now_s() - g_touch.look_down_t;
        float mv = hypotf(x - g_touch.look_down_x, y - g_touch.look_down_y);
        if (dt < 0.3 && mv < 24) { in.click = true; in.swing = true; }
        g_touch.look_id = -1; in.btn_act = false;
      }
    }
    if (act == AMOTION_ACTION_UP || act == AMOTION_ACTION_CANCEL) {
      g_touch.joy_id = g_touch.look_id = -1;
      in.joy_x = in.joy_y = 0; in.btn_act = false; in.btn_jump = false;
    }
  }
}

// ---------- 渲染线程 ----------
static std::atomic<bool> g_running{false};
static ANativeWindow* g_window = nullptr;
static AInputQueue* g_input_queue = nullptr;
static ANativeActivity* g_act = nullptr;
static bool g_engine_ready = false;

static void render_loop() {
  EGLDisplay dpy = peglGetDisplay(EGL_DEFAULT_DISPLAY);
  if (!dpy || !peglInitialize(dpy, nullptr, nullptr)) {
    logf_("[android] eglInitialize failed\n"); return;
  }
  const EGLint cfg_attrs[] = {
    EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
    EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
    EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
    EGL_DEPTH_SIZE, 24, EGL_NONE};
  EGLConfig cfg; EGLint ncfg = 0;
  if (!peglChooseConfig(dpy, cfg_attrs, &cfg, 1, &ncfg) || ncfg < 1) {
    logf_("[android] eglChooseConfig failed\n"); return;
  }
  EGLint fmt = 0;
  peglGetConfigAttrib(dpy, cfg, EGL_NATIVE_VISUAL_ID, &fmt);
  pWinGeom(g_window, 0, 0, fmt);
  EGLSurface surf = peglCreateWindowSurface(dpy, cfg, g_window, nullptr);
  const EGLint ctx_attrs[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
  EGLContext ctx = peglCreateContext(dpy, cfg, EGL_NO_CONTEXT, ctx_attrs);
  if (!surf || !ctx || !peglMakeCurrent(dpy, surf, surf, ctx)) {
    logf_("[android] egl context/surface failed\n"); return;
  }
  int W = pWinW(g_window), H = pWinH(g_window);
  if (W <= 0) W = 1280; if (H <= 0) H = 720;
  {
    std::lock_guard<std::mutex> lk(g_touch.mu);
    g_touch.screen_w = W;
  }
  if (!gl_load_all([](const char* n) -> void* {
        void* p = g_gles ? dlsym(g_gles, n) : nullptr;
        if (!p) p = (void*)&dummy_gl_fn;  // GLES 没有的（如 glPointSize）给空函数
        return p;
      })) {
    logf_("[android] gl load failed\n"); return;
  }
  extract_assets(g_act);
  engine_resize(W, H);
  if (!g_engine_ready) { engine_init(); g_engine_ready = true; }
  engine_set_touch_mode(true);
  double last = now_s(), t0 = last;
  while (g_running) {
    // 泵输入
    if (g_input_queue) {
      AInputEvent* ev = nullptr;
      while (pIQGet(g_input_queue, &ev) >= 0 && ev) {
        if (pIQPre(g_input_queue, ev)) continue;
        int handled = 0;
        if (pEvType(ev) == AINPUT_EVENT_TYPE_MOTION) {
          handle_motion(ev); handled = 1;
        }
        pIQFinish(g_input_queue, ev, handled);
        ev = nullptr;
      }
    }
    Input in;
    {
      std::lock_guard<std::mutex> lk(g_touch.mu);
      in = g_touch.in;
      g_touch.in.look_dx = g_touch.in.look_dy = 0;
      g_touch.in.click = g_touch.in.swing = false;
      g_touch.in.btn_jump = false;
    }
    double t = now_s(); float dt = (float)(t - last); last = t;
    engine_update(dt, in);
    if (engine_quit_requested()) break;
    engine_render((float)(t - t0));
    peglSwapBuffers(dpy, surf);
  }
  peglMakeCurrent(dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
  peglDestroySurface(dpy, surf);
  peglDestroyContext(dpy, ctx);
  peglTerminate(dpy);
}
static std::thread g_thread;
static void start_render() {
  if (g_running || !g_window) return;
  g_running = true;
  g_thread = std::thread(render_loop);
}
static void stop_render() {
  g_running = false;
  if (g_thread.joinable()) g_thread.join();
}

// ---------- NativeActivity 回调 ----------
static void on_window_created(ANativeActivity*, ANativeWindow* w) {
  g_window = w; start_render();
}
static void on_window_destroyed(ANativeActivity*, ANativeWindow*) {
  stop_render(); g_window = nullptr;
}
static void on_input_created(ANativeActivity*, AInputQueue* q) { g_input_queue = q; }
static void on_input_destroyed(ANativeActivity*, AInputQueue*) { g_input_queue = nullptr; }
static void on_destroy(ANativeActivity*) { stop_render(); }

extern "C" __attribute__((visibility("default")))
void ANativeActivity_onCreate(ANativeActivity* act, void*, size_t) {
  g_act = act;
  void* android = dlopen("libandroid.so", RTLD_NOW);
  void* egl = dlopen("libEGL.so", RTLD_NOW);
  g_gles = dlopen("libGLESv3.so", RTLD_NOW);
  if (!android || !egl || !g_gles) {
    logf_("[android] dlopen failed android=%p egl=%p gles=%p\n", android, egl, g_gles);
    return;
  }
#define SYM(lib, name) p##name = (PFN_##name)dlsym(lib, #name)
  SYM(android, AAssetManager_open); SYM(android, AAsset_read);
  SYM(android, AAsset_close);
  pWinW = (PFN_ANativeWindow_getWidth)dlsym(android, "ANativeWindow_getWidth");
  pWinH = (PFN_ANativeWindow_getHeight)dlsym(android, "ANativeWindow_getHeight");
  pWinGeom = (PFN_ANativeWindow_setBuffersGeometry)dlsym(
      android, "ANativeWindow_setBuffersGeometry");
  pIQGet = (PFN_AInputQueue_getEvent)dlsym(android, "AInputQueue_getEvent");
  pIQPre = (PFN_AInputQueue_preDispatchEvent)dlsym(
      android, "AInputQueue_preDispatchEvent");
  pIQFinish = (PFN_AInputQueue_finishEvent)dlsym(
      android, "AInputQueue_finishEvent");
  pEvType = (PFN_AInputEvent_getType)dlsym(android, "AInputEvent_getType");
  pMotAction = (PFN_AMotionEvent_getAction)dlsym(android, "AMotionEvent_getAction");
  pMotCount = (PFN_AMotionEvent_getPointerCount)dlsym(
      android, "AMotionEvent_getPointerCount");
  pMotX = (PFN_AMotionEvent_getX)dlsym(android, "AMotionEvent_getX");
  pMotY = (PFN_AMotionEvent_getY)dlsym(android, "AMotionEvent_getY");
  pMotId = (PFN_AMotionEvent_getPointerId)dlsym(android, "AMotionEvent_getPointerId");
  peglGetDisplay = (PFN_eglGetDisplay)dlsym(egl, "eglGetDisplay");
  peglInitialize = (PFN_eglInitialize)dlsym(egl, "eglInitialize");
  peglChooseConfig = (PFN_eglChooseConfig)dlsym(egl, "eglChooseConfig");
  peglGetConfigAttrib = (PFN_eglGetConfigAttrib)dlsym(egl, "eglGetConfigAttrib");
  peglCreateWindowSurface =
      (PFN_eglCreateWindowSurface)dlsym(egl, "eglCreateWindowSurface");
  peglCreateContext = (PFN_eglCreateContext)dlsym(egl, "eglCreateContext");
  peglMakeCurrent = (PFN_eglMakeCurrent)dlsym(egl, "eglMakeCurrent");
  peglSwapBuffers = (PFN_eglSwapBuffers)dlsym(egl, "eglSwapBuffers");
  peglDestroySurface = (PFN_eglDestroySurface)dlsym(egl, "eglDestroySurface");
  peglDestroyContext = (PFN_eglDestroyContext)dlsym(egl, "eglDestroyContext");
  peglTerminate = (PFN_eglTerminate)dlsym(egl, "eglTerminate");
#undef SYM
  act->callbacks->onNativeWindowCreated = on_window_created;
  act->callbacks->onNativeWindowDestroyed = on_window_destroyed;
  act->callbacks->onInputQueueCreated = on_input_created;
  act->callbacks->onInputQueueDestroyed = on_input_destroyed;
  act->callbacks->onDestroy = on_destroy;
  logf_("[android] onCreate ok sdk=%d internal=%s\n", act->sdkVersion,
        act->internalDataPath ? act->internalDataPath : "(null)");
}
