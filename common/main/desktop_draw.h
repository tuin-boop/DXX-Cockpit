#pragma once
void desktop_draw(GLenum,GLint,GLsizei);
extern "C" {
void dqgl_TexImage2D(GLenum,GLint,GLint,GLsizei,GLsizei,GLint,GLenum,GLenum,const void *);
void dqgl_TexParameteri(GLenum,GLenum,GLint);
void dqgl_DeleteTextures(GLsizei,const GLuint *);
void dqgl_BindTexture(GLenum,GLuint);
}
#define glDrawArrays desktop_draw
#define glTexImage2D dqgl_TexImage2D
#define glTexParameteri dqgl_TexParameteri
#define glDeleteTextures dqgl_DeleteTextures
#define glBindTexture dqgl_BindTexture
#ifndef GL_GENERATE_MIPMAP
#define GL_GENERATE_MIPMAP 0x8191
#endif
