// ShuttleforgeCut Engine - minimal OpenGL 3.3 declarations (no external headers)
#pragma once
#if defined(__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__)
// iOS:用系统 GLES3 头,不自声明函数指针(与系统头冲突)
#include <OpenGLES/ES3/gl.h>
#ifndef GL_PROGRAM_POINT_SIZE
#define GL_PROGRAM_POINT_SIZE 0x8642
#endif
#ifndef GL_DEPTH_CLAMP
#define GL_DEPTH_CLAMP 0x864F
#endif
#ifndef GL_POLYGON_OFFSET_FILL
#define GL_POLYGON_OFFSET_FILL 0x8037
#endif
bool gl_load_all(void* (*getproc)(const char*));
#else
#include <cstdint>
#include <cstddef>
typedef unsigned int GLenum; typedef unsigned int GLuint; typedef int GLint;
typedef int GLsizei; typedef unsigned char GLboolean; typedef float GLfloat;
typedef double GLdouble; typedef void GLvoid; typedef char GLchar;
typedef ptrdiff_t GLsizeiptr; typedef ptrdiff_t GLintptr;
#define GL_FALSE 0
#define GL_TRUE 1
#define GL_TRIANGLES 0x0004
#define GL_POINTS 0x0000
#define GL_ONE 0x0001
#define GL_SRC_ALPHA 0x0302
#define GL_ONE_MINUS_SRC_ALPHA 0x0303
#define GL_PROGRAM_POINT_SIZE 0x8642
#define GL_DEPTH_TEST 0x0B71
#define GL_LESS 0x0201
#define GL_LEQUAL 0x0203
#define GL_BLEND 0x0BE2
#define GL_SRC_ALPHA 0x0302
#define GL_ONE_MINUS_SRC_ALPHA 0x0303
#define GL_CULL_FACE 0x0B44
#define GL_BACK 0x0405
#define GL_FRONT 0x0404
#define GL_COLOR_BUFFER_BIT 0x4000
#define GL_DEPTH_BUFFER_BIT 0x0100
#define GL_FLOAT 0x1406
#define GL_UNSIGNED_INT 0x1405
#define GL_UNSIGNED_BYTE 0x1401
#define GL_ARRAY_BUFFER 0x8892
#define GL_ELEMENT_ARRAY_BUFFER 0x8893
#define GL_STATIC_DRAW 0x88E4
#define GL_DYNAMIC_DRAW 0x88E8
#define GL_VERTEX_SHADER 0x8B31
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_TEXTURE_2D 0x0DE1
#define GL_TEXTURE0 0x84C0
#define GL_RGB 0x1907
#define GL_RGBA 0x1908
#define GL_RGBA8 0x8058
#define GL_RGB8 0x8051
#define GL_SRGB8_ALPHA8 0x8C43
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#define GL_LINEAR 0x2601
#define GL_LINEAR_MIPMAP_LINEAR 0x2703
#define GL_REPEAT 0x2901
#define GL_CLAMP_TO_EDGE 0x812F
#define GL_FRAMEBUFFER 0x8D40
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_DEPTH_ATTACHMENT 0x8D00
#define GL_DEPTH_COMPONENT 0x1902
#define GL_DEPTH_COMPONENT24 0x81A6
#define GL_RENDERBUFFER 0x8D41
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#define GL_VIEWPORT 0x0BA2
#define GL_ALPHA_TEST 0x0BC0
#define GL_POLYGON_OFFSET_FILL 0x8037
#define GL_DEPTH_CLAMP 0x864F
#define GL_MULTISAMPLE 0x809D
#define GL_SAMPLE_ALPHA_TO_COVERAGE 0x809E
#define GL_RGBA16F 0x881A
#define GL_HALF_FLOAT 0x140B
#define GL_TEXTURE_COMPARE_MODE 0x884C
#define GL_COMPARE_REF_TO_TEXTURE 0x884E
#define GL_TEXTURE_COMPARE_FUNC 0x884D
#define GL_DEPTH_TEXTURE_MODE 0x884B
#define GL_LUMINANCE 0x1909

#define GL_FUNCS(X) \
X(void, glClearColor, (GLfloat,GLfloat,GLfloat,GLfloat)) \
X(void, glClear, (GLenum)) \
X(void, glEnable, (GLenum)) \
X(void, glDisable, (GLenum)) \
X(void, glDepthFunc, (GLenum)) \
X(void, glDepthMask, (GLboolean)) \
X(void, glBlendFunc, (GLenum,GLenum)) \
X(void, glCullFace, (GLenum)) \
X(void, glViewport, (GLint,GLint,GLsizei,GLsizei)) \
X(void, glGenBuffers, (GLsizei,GLuint*)) \
X(void, glBindBuffer, (GLenum,GLuint)) \
X(void, glBufferData, (GLenum,GLsizeiptr,const GLvoid*,GLenum)) \
X(void, glBufferSubData, (GLenum,GLintptr,GLsizeiptr,const GLvoid*)) \
X(void, glGenVertexArrays, (GLsizei,GLuint*)) \
X(void, glBindVertexArray, (GLuint)) \
X(void, glVertexAttribPointer, (GLuint,GLint,GLenum,GLboolean,GLsizei,const GLvoid*)) \
X(void, glEnableVertexAttribArray, (GLuint)) \
X(void, glDrawElements, (GLenum,GLsizei,GLenum,const GLvoid*)) \
X(void, glDrawArrays, (GLenum,GLint,GLsizei)) \
X(GLuint, glCreateShader, (GLenum)) \
X(void, glShaderSource, (GLuint,GLsizei,const GLchar* const*,const GLint*)) \
X(void, glCompileShader, (GLuint)) \
X(void, glGetShaderiv, (GLuint,GLenum,GLint*)) \
X(void, glGetShaderInfoLog, (GLuint,GLsizei,GLsizei*,GLchar*)) \
X(GLuint, glCreateProgram, ()) \
X(void, glAttachShader, (GLuint,GLuint)) \
X(void, glLinkProgram, (GLuint)) \
X(void, glGetProgramiv, (GLuint,GLenum,GLint*)) \
X(void, glGetProgramInfoLog, (GLuint,GLsizei,GLsizei*,GLchar*)) \
X(void, glUseProgram, (GLuint)) \
X(GLint, glGetUniformLocation, (GLuint,const GLchar*)) \
X(void, glUniform1i, (GLint,GLint)) \
X(void, glUniform1f, (GLint,GLfloat)) \
X(void, glUniform2f, (GLint,GLfloat,GLfloat)) \
X(void, glUniform3f, (GLint,GLfloat,GLfloat,GLfloat)) \
X(void, glUniform4f, (GLint,GLfloat,GLfloat,GLfloat,GLfloat)) \
X(void, glUniformMatrix4fv, (GLint,GLsizei,GLboolean,const GLfloat*)) \
X(void, glGenTextures, (GLsizei,GLuint*)) \
X(void, glBindTexture, (GLenum,GLuint)) \
X(void, glTexImage2D, (GLenum,GLint,GLint,GLsizei,GLsizei,GLint,GLenum,GLenum,const GLvoid*)) \
X(void, glTexSubImage2D, (GLenum,GLint,GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,const GLvoid*)) \
X(void, glCopyTexImage2D, (GLenum,GLint,GLenum,GLint,GLint,GLsizei,GLsizei,GLint)) \
X(void, glTexParameteri, (GLenum,GLenum,GLint)) \
X(void, glTexParameterf, (GLenum,GLenum,GLfloat)) \
X(void, glGenerateMipmap, (GLenum)) \
X(void, glActiveTexture, (GLenum)) \
X(void, glGenFramebuffers, (GLsizei,GLuint*)) \
X(void, glBindFramebuffer, (GLenum,GLuint)) \
X(void, glFramebufferTexture2D, (GLenum,GLenum,GLenum,GLuint,GLint)) \
X(GLenum, glCheckFramebufferStatus, (GLenum)) \
X(void, glReadPixels, (GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,GLvoid*)) \
X(void, glPolygonOffset, (GLfloat,GLfloat)) \
X(void, glDrawBuffers, (GLsizei,const GLenum*)) \
X(void, glGenRenderbuffers, (GLsizei,GLuint*)) \
X(void, glBindRenderbuffer, (GLenum,GLuint)) \
X(void, glRenderbufferStorage, (GLenum,GLenum,GLsizei,GLsizei)) \
X(void, glFramebufferRenderbuffer, (GLenum,GLenum,GLenum,GLuint)) \
X(GLenum, glGetError, ()) \
X(void, glFinish, ()) \
X(void, glPointSize, (GLfloat))

#define DECL(ret,name,args) extern ret (*name) args;
GL_FUNCS(DECL)
#undef DECL
bool gl_load_all(void* (*getproc)(const char*));
#endif // iOS
