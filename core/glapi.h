/* OpenGL headers for each platform. On Windows opengl32 only exports GL 1.1, so the
   newer entry points are function pointers filled in by ph_gl_load(). */
#ifndef PH_GLAPI_H
#define PH_GLAPI_H
#if defined(__APPLE__)
#  define GL_SILENCE_DEPRECATION 1
#  include <OpenGL/gl.h>
#  include <OpenGL/glext.h>
#elif defined(_WIN32)
#  include <windows.h>
#  include <GL/gl.h>
#  include <stddef.h>
typedef char GLchar;
typedef ptrdiff_t GLsizeiptr;
#  define GL_FRAGMENT_SHADER 0x8B30
#  define GL_VERTEX_SHADER 0x8B31
#  define GL_COMPILE_STATUS 0x8B81
#  define GL_LINK_STATUS 0x8B82
#  define GL_ARRAY_BUFFER 0x8892
#  define GL_STATIC_DRAW 0x88E4
#  define GL_TEXTURE0 0x84C0
#  define GL_CLAMP_TO_EDGE 0x812F
#  define GL_FRAMEBUFFER 0x8D40
#  define GL_COLOR_ATTACHMENT0 0x8CE0
#  define GL_FRAMEBUFFER_BINDING 0x8CA6
#  define PH_GL_FUNCS(X) \
  X(GLuint, glCreateShader, (GLenum)) \
  X(void, glShaderSource, (GLuint, GLsizei, const GLchar *const *, const GLint *)) \
  X(void, glCompileShader, (GLuint)) \
  X(void, glGetShaderiv, (GLuint, GLenum, GLint *)) \
  X(void, glGetShaderInfoLog, (GLuint, GLsizei, GLsizei *, GLchar *)) \
  X(void, glDeleteShader, (GLuint)) \
  X(GLuint, glCreateProgram, (void)) \
  X(void, glAttachShader, (GLuint, GLuint)) \
  X(void, glBindAttribLocation, (GLuint, GLuint, const GLchar *)) \
  X(void, glLinkProgram, (GLuint)) \
  X(void, glGetProgramiv, (GLuint, GLenum, GLint *)) \
  X(void, glGetProgramInfoLog, (GLuint, GLsizei, GLsizei *, GLchar *)) \
  X(void, glDeleteProgram, (GLuint)) \
  X(void, glUseProgram, (GLuint)) \
  X(GLint, glGetUniformLocation, (GLuint, const GLchar *)) \
  X(void, glUniform1f, (GLint, GLfloat)) \
  X(void, glUniform2f, (GLint, GLfloat, GLfloat)) \
  X(void, glUniform1i, (GLint, GLint)) \
  X(void, glGenBuffers, (GLsizei, GLuint *)) \
  X(void, glBindBuffer, (GLenum, GLuint)) \
  X(void, glBufferData, (GLenum, GLsizeiptr, const void *, GLenum)) \
  X(void, glDeleteBuffers, (GLsizei, const GLuint *)) \
  X(void, glEnableVertexAttribArray, (GLuint)) \
  X(void, glVertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void *)) \
  X(void, glActiveTexture, (GLenum)) \
  X(void, glGenFramebuffers, (GLsizei, GLuint *)) \
  X(void, glBindFramebuffer, (GLenum, GLuint)) \
  X(void, glFramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint)) \
  X(void, glDeleteFramebuffers, (GLsizei, const GLuint *))
#  define X(ret, name, args) extern ret (APIENTRY *ph_##name) args;
PH_GL_FUNCS(X)
#  undef X
#  ifndef PH_GLAPI_NO_REDIRECT
#    define glCreateShader ph_glCreateShader
#    define glShaderSource ph_glShaderSource
#    define glCompileShader ph_glCompileShader
#    define glGetShaderiv ph_glGetShaderiv
#    define glGetShaderInfoLog ph_glGetShaderInfoLog
#    define glDeleteShader ph_glDeleteShader
#    define glCreateProgram ph_glCreateProgram
#    define glAttachShader ph_glAttachShader
#    define glBindAttribLocation ph_glBindAttribLocation
#    define glLinkProgram ph_glLinkProgram
#    define glGetProgramiv ph_glGetProgramiv
#    define glGetProgramInfoLog ph_glGetProgramInfoLog
#    define glDeleteProgram ph_glDeleteProgram
#    define glUseProgram ph_glUseProgram
#    define glGetUniformLocation ph_glGetUniformLocation
#    define glUniform1f ph_glUniform1f
#    define glUniform2f ph_glUniform2f
#    define glUniform1i ph_glUniform1i
#    define glGenBuffers ph_glGenBuffers
#    define glBindBuffer ph_glBindBuffer
#    define glBufferData ph_glBufferData
#    define glDeleteBuffers ph_glDeleteBuffers
#    define glEnableVertexAttribArray ph_glEnableVertexAttribArray
#    define glVertexAttribPointer ph_glVertexAttribPointer
#    define glActiveTexture ph_glActiveTexture
#    define glGenFramebuffers ph_glGenFramebuffers
#    define glBindFramebuffer ph_glBindFramebuffer
#    define glFramebufferTexture2D ph_glFramebufferTexture2D
#    define glDeleteFramebuffers ph_glDeleteFramebuffers
#  endif
#else
#  define GL_GLEXT_PROTOTYPES 1
#  include <GL/gl.h>
#  include <GL/glext.h>
#endif
#endif
