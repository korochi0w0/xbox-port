#ifndef XBOX_GLES_GL_H__
#define XBOX_GLES_GL_H__
/* GLES 1.1 facade. On the console it sits on pbgl plus our own vertex buffer
   objects (platform/xbox/xbox_gl.cpp); on a PC test build it is desktop GL. */
#ifdef NXDK
	#ifndef GL_GLEXT_PROTOTYPES
	#define GL_GLEXT_PROTOTYPES
	#endif
	extern "C" {
	#include <GL/gl.h>
	#include <GL/glext.h>
	}
	#ifndef GL_ARRAY_BUFFER
	#define GL_ARRAY_BUFFER 0x8892
	#endif
	#ifndef GL_STATIC_DRAW
	#define GL_STATIC_DRAW 0x88E4
	#define GL_DYNAMIC_DRAW 0x88E8
	#endif
	void xglBindBuffer(GLenum target, GLuint id);
	void xglBufferData(GLenum target, int bytes, const void* data, GLenum usage);
	void xglDeleteBuffers(GLsizei n, const GLuint* ids);
	void xglVertexPointer(GLint size, GLenum type, GLsizei stride, const void* offset);
	void xglTexCoordPointer(GLint size, GLenum type, GLsizei stride, const void* offset);
	void xglColorPointer(GLint size, GLenum type, GLsizei stride, const void* offset);
	void xglDrawArrays(GLenum mode, GLint first, GLsizei count);
	#define glBindBuffer      xglBindBuffer
	#define glBufferData      xglBufferData
	#define glDeleteBuffers   xglDeleteBuffers
	#define glVertexPointer   xglVertexPointer
	#define glTexCoordPointer xglTexCoordPointer
	#define glColorPointer    xglColorPointer
	#define glDrawArrays      xglDrawArrays
#else
	#define GL_GLEXT_PROTOTYPES
	#include <GL/gl.h>
	#include <GL/glext.h>
#endif
#define glFogx(a, b)            glFogi(a, b)
#define glOrthof(a, b, c, d, e, f) glOrtho(a, b, c, d, e, f)
#define glDepthRangef(a, b)     glDepthRange(a, b)
#define gluPerspective          mcGluPerspective
#endif
