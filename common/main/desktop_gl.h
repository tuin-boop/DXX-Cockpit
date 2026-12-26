#pragma once
#define NOMINMAX
#include <SDL.h>
#include <SDL_opengl.h>
using EGLContext=SDL_GLContext;
#define EGL_NO_CONTEXT nullptr
#define eglGetCurrentContext SDL_GL_GetCurrentContext
#define glActiveTexture ([](){static auto f=reinterpret_cast<PFNGLACTIVETEXTUREPROC>(SDL_GL_GetProcAddress("glActiveTexture"));return f;}())
#define glAttachShader ([](){static auto f=reinterpret_cast<PFNGLATTACHSHADERPROC>(SDL_GL_GetProcAddress("glAttachShader"));return f;}())
#define glBindBuffer ([](){static auto f=reinterpret_cast<PFNGLBINDBUFFERPROC>(SDL_GL_GetProcAddress("glBindBuffer"));return f;}())
#define glBindVertexArray ([](){static auto f=reinterpret_cast<PFNGLBINDVERTEXARRAYPROC>(SDL_GL_GetProcAddress("glBindVertexArray"));return f;}())
#define glBlendColor ([](){static auto f=reinterpret_cast<PFNGLBLENDCOLORPROC>(SDL_GL_GetProcAddress("glBlendColor"));return f;}())
#define glBlendEquation ([](){static auto f=reinterpret_cast<PFNGLBLENDEQUATIONPROC>(SDL_GL_GetProcAddress("glBlendEquation"));return f;}())
#define glBlendEquationSeparate ([](){static auto f=reinterpret_cast<PFNGLBLENDEQUATIONSEPARATEPROC>(SDL_GL_GetProcAddress("glBlendEquationSeparate"));return f;}())
#define glBlendFuncSeparate ([](){static auto f=reinterpret_cast<PFNGLBLENDFUNCSEPARATEPROC>(SDL_GL_GetProcAddress("glBlendFuncSeparate"));return f;}())
#define glCompileShader ([](){static auto f=reinterpret_cast<PFNGLCOMPILESHADERPROC>(SDL_GL_GetProcAddress("glCompileShader"));return f;}())
#define glCreateProgram ([](){static auto f=reinterpret_cast<PFNGLCREATEPROGRAMPROC>(SDL_GL_GetProcAddress("glCreateProgram"));return f;}())
#define glCreateShader ([](){static auto f=reinterpret_cast<PFNGLCREATESHADERPROC>(SDL_GL_GetProcAddress("glCreateShader"));return f;}())
#define glDeleteProgram ([](){static auto f=reinterpret_cast<PFNGLDELETEPROGRAMPROC>(SDL_GL_GetProcAddress("glDeleteProgram"));return f;}())
#define glDeleteShader ([](){static auto f=reinterpret_cast<PFNGLDELETESHADERPROC>(SDL_GL_GetProcAddress("glDeleteShader"));return f;}())
#define glDisableVertexAttribArray ([](){static auto f=reinterpret_cast<PFNGLDISABLEVERTEXATTRIBARRAYPROC>(SDL_GL_GetProcAddress("glDisableVertexAttribArray"));return f;}())
#define glEnableVertexAttribArray ([](){static auto f=reinterpret_cast<PFNGLENABLEVERTEXATTRIBARRAYPROC>(SDL_GL_GetProcAddress("glEnableVertexAttribArray"));return f;}())
#define glGenerateMipmap ([](){static auto f=reinterpret_cast<PFNGLGENERATEMIPMAPPROC>(SDL_GL_GetProcAddress("glGenerateMipmap"));return f;}())
#define glGetActiveUniform ([](){static auto f=reinterpret_cast<PFNGLGETACTIVEUNIFORMPROC>(SDL_GL_GetProcAddress("glGetActiveUniform"));return f;}())
#define glGetProgramInfoLog ([](){static auto f=reinterpret_cast<PFNGLGETPROGRAMINFOLOGPROC>(SDL_GL_GetProcAddress("glGetProgramInfoLog"));return f;}())
#define glGetProgramiv ([](){static auto f=reinterpret_cast<PFNGLGETPROGRAMIVPROC>(SDL_GL_GetProcAddress("glGetProgramiv"));return f;}())
#define glGetShaderInfoLog ([](){static auto f=reinterpret_cast<PFNGLGETSHADERINFOLOGPROC>(SDL_GL_GetProcAddress("glGetShaderInfoLog"));return f;}())
#define glGetShaderiv ([](){static auto f=reinterpret_cast<PFNGLGETSHADERIVPROC>(SDL_GL_GetProcAddress("glGetShaderiv"));return f;}())
#define glGetUniformLocation ([](){static auto f=reinterpret_cast<PFNGLGETUNIFORMLOCATIONPROC>(SDL_GL_GetProcAddress("glGetUniformLocation"));return f;}())
#define glLinkProgram ([](){static auto f=reinterpret_cast<PFNGLLINKPROGRAMPROC>(SDL_GL_GetProcAddress("glLinkProgram"));return f;}())
#define glShaderSource ([](){static auto f=reinterpret_cast<PFNGLSHADERSOURCEPROC>(SDL_GL_GetProcAddress("glShaderSource"));return f;}())
#define glUniform1f ([](){static auto f=reinterpret_cast<PFNGLUNIFORM1FPROC>(SDL_GL_GetProcAddress("glUniform1f"));return f;}())
#define glUniform1i ([](){static auto f=reinterpret_cast<PFNGLUNIFORM1IPROC>(SDL_GL_GetProcAddress("glUniform1i"));return f;}())
#define glUniform2f ([](){static auto f=reinterpret_cast<PFNGLUNIFORM2FPROC>(SDL_GL_GetProcAddress("glUniform2f"));return f;}())
#define glUniform2fv ([](){static auto f=reinterpret_cast<PFNGLUNIFORM2FVPROC>(SDL_GL_GetProcAddress("glUniform2fv"));return f;}())
#define glUniform3fv ([](){static auto f=reinterpret_cast<PFNGLUNIFORM3FVPROC>(SDL_GL_GetProcAddress("glUniform3fv"));return f;}())
#define glUniform4f ([](){static auto f=reinterpret_cast<PFNGLUNIFORM4FPROC>(SDL_GL_GetProcAddress("glUniform4f"));return f;}())
#define glUniform4fv ([](){static auto f=reinterpret_cast<PFNGLUNIFORM4FVPROC>(SDL_GL_GetProcAddress("glUniform4fv"));return f;}())
#define glUniformMatrix4fv ([](){static auto f=reinterpret_cast<PFNGLUNIFORMMATRIX4FVPROC>(SDL_GL_GetProcAddress("glUniformMatrix4fv"));return f;}())
#define glUseProgram ([](){static auto f=reinterpret_cast<PFNGLUSEPROGRAMPROC>(SDL_GL_GetProcAddress("glUseProgram"));return f;}())
#define glVertexAttrib4f ([](){static auto f=reinterpret_cast<PFNGLVERTEXATTRIB4FPROC>(SDL_GL_GetProcAddress("glVertexAttrib4f"));return f;}())
#define glVertexAttribPointer ([](){static auto f=reinterpret_cast<PFNGLVERTEXATTRIBPOINTERPROC>(SDL_GL_GetProcAddress("glVertexAttribPointer"));return f;}())
#undef FAR
#undef near
#define glBindFramebuffer ([](){static auto f=reinterpret_cast<PFNGLBINDFRAMEBUFFERPROC>(SDL_GL_GetProcAddress("glBindFramebuffer"));return f;}())
#define glGenFramebuffers ([](){static auto f=reinterpret_cast<PFNGLGENFRAMEBUFFERSPROC>(SDL_GL_GetProcAddress("glGenFramebuffers"));return f;}())
#define glFramebufferTexture2D ([](){static auto f=reinterpret_cast<PFNGLFRAMEBUFFERTEXTURE2DPROC>(SDL_GL_GetProcAddress("glFramebufferTexture2D"));return f;}())
#define glCheckFramebufferStatus ([](){static auto f=reinterpret_cast<PFNGLCHECKFRAMEBUFFERSTATUSPROC>(SDL_GL_GetProcAddress("glCheckFramebufferStatus"));return f;}())
