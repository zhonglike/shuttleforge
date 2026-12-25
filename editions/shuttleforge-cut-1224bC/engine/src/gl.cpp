#if defined(__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__)
bool gl_load_all(void* (*)(const char*)){return true;} // iOS系统GLES直连
#else
#include "gl.h"
#define DEF(ret,name,args) ret (*name) args = nullptr;
GL_FUNCS(DEF)
#undef DEF
bool gl_load_all(void* (*getproc)(const char*)) {
    bool ok = true;
#define LOAD(ret,name,args) name = (ret (*) args) getproc(#name); if (!name) ok = false;
    GL_FUNCS(LOAD)
#undef LOAD
    return ok;
}

#endif
