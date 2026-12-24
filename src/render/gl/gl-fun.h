/*
** gl-fun.h
**
** This file is part of mkxp.
**
** Copyright (C) 2014 Jonas Kulla <Nyocurio@gmail.com>
**
** mkxp is free software: you can redistribute it and/or modify
** it under the terms of the GNU General Public License as published by
** the Free Software Foundation, either version 2 of the License, or
** (at your option) any later version.
**
** mkxp is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
** GNU General Public License for more details.
**
** You should have received a copy of the GNU General Public License
** along with mkxp.  If not, see <http://www.gnu.org/licenses/>.
*/

#pragma once
#ifdef RENDER_GL_MKXP
	#include <SDL3/SDL_opengl.h>

namespace Render{
	namespace OpenGL{
		inline bool UnpackSubImage_Enabled;
		inline bool VAO_Enabled;
		inline bool NpotRepeat_Enabled;

		/* Etc */
		typedef GLenum (APIENTRYP GL_GetErrorProc) (void);
		typedef void (APIENTRYP GL_ClearColorProc) (GLclampf red, GLclampf green, GLclampf blue, GLclampf alpha);
		typedef void (APIENTRYP GL_ClearProc) (GLbitfield mask);
		typedef const GLubyte * (APIENTRYP GL_GetStringProc) (GLenum name);
		typedef void (APIENTRYP GL_GetIntegerVProc) (GLenum pname, GLint *params);
		typedef void (APIENTRYP GL_PixelStoreIProc) (GLenum pname, GLint param);
		typedef void (APIENTRYP GL_ReadPixelsProc) (GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, GLvoid *pixels);
		typedef void (APIENTRYP GL_EnableProc) (GLenum cap);
		typedef void (APIENTRYP GL_DisableProc) (GLenum cap);
		typedef void (APIENTRYP GL_ScissorProc) (GLint x, GLint y, GLsizei width, GLsizei height);
		typedef void (APIENTRYP GL_ViewportProc) (GLint x, GLint y, GLsizei width, GLsizei height);
		typedef void (APIENTRYP GL_BlendFuncProc) (GLenum sfactor, GLenum dfactor);
		typedef void (APIENTRYP GL_BlendFuncSeparateProc) (GLenum sfactorRGB, GLenum dfactorRGB, GLenum sfactorAlpha, GLenum dfactorAlpha);
		typedef void (APIENTRYP GL_BlendEquationProc) (GLenum mode);
		typedef void (APIENTRYP GL_DrawElementsProc) (GLenum mode, GLsizei count, GLenum type, const GLvoid *indices);

		/* Texture */
		typedef void (APIENTRYP GL_GenerateTexturesProc) (GLsizei n, GLuint *textures);
		typedef void (APIENTRYP GL_DeleteTexturesProc) (GLsizei n, const GLuint *textures);
		typedef void (APIENTRYP GL_BindTextureProc) (GLenum target, GLuint texture);
		typedef void (APIENTRYP GL_TextureImage2DProc) (GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const GLvoid *pixels);
		typedef void (APIENTRYP GL_TextureSubImage2DProc) (GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const GLvoid *pixels);
		typedef void (APIENTRYP GL_TextureParameterIProc) (GLenum target, GLenum pname, GLint param);
		typedef void (APIENTRYP GL_ActiveTextureProc) (GLenum texture);
		typedef void (APIENTRYP GL_GenerateMipmapProc) (GLenum texture);

		/* Debugging */
		typedef void (APIENTRY *GL_DebugProc) (GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* message, const void *userParam);
		typedef void (APIENTRYP GL_DebugMessageCallbackProc) (GL_DebugProc callback, const void *userParam);

		/* Buffer object */
		typedef void (APIENTRYP GL_GenerateBuffersProc) (GLsizei n, GLuint* buffers);
		typedef void (APIENTRYP GL_DeleteBuffersProc) (GLsizei n, const GLuint* buffers);
		typedef void (APIENTRYP GL_BindBufferProc) (GLenum target, GLuint buffer);
		typedef void (APIENTRYP GL_BufferDataProc) (GLenum target, GLsizeiptr size, const GLvoid* data, GLenum usage);
		typedef void (APIENTRYP GL_BufferSubDataProc) (GLenum target, GLintptr offset, GLsizeiptr size, const GLvoid* data);

		/* Shader */
		typedef GLuint (APIENTRYP GL_CreateShaderProc) (GLenum type);
		typedef void (APIENTRYP GL_DeleteShaderProc) (GLuint shader);
		typedef void (APIENTRYP GL_ShaderSourceProc) (GLuint shader, GLsizei count, const GLchar* const* strings, const GLint* lengths);
		typedef void (APIENTRYP GL_CompileShaderProc) (GLuint shader);
		typedef void (APIENTRYP GL_AttachShaderProc) (GLuint program, GLuint shader);
		typedef void (APIENTRYP GL_GetShaderIVProc) (GLuint shader, GLenum pname, GLint* param);
		typedef void (APIENTRYP GL_GetShaderInfoLogProc) (GLuint shader, GLsizei bufSize, GLsizei* length, GLchar* infoLog);

		/* Program */
		typedef GLuint (APIENTRYP GL_CreateProgramProc)   (void);
		typedef void (APIENTRYP GL_DeleteProgramProc)     (GLuint program);
		typedef void (APIENTRYP GL_UseProgramProc)        (GLuint program);
		typedef void (APIENTRYP GL_LinkProgramProc)       (GLuint program);
		typedef void (APIENTRYP GL_GetProgramIVProc)      (GLuint program, GLenum pname, GLint* param);
		typedef void (APIENTRYP GL_GetProgramInfoLogProc) (GLuint program, GLsizei bufSize, GLsizei* length, GLchar* infoLog);

		/* Uniform */
		typedef GLint (APIENTRYP GL_GetUniformLoacationProcProc) (GLuint program, const GLchar* name);
		typedef void (APIENTRYP GL_SetUniformFloat1Proc)         (GLint location, GLfloat v0);
		typedef void (APIENTRYP GL_SetUniformFloat2Proc)         (GLint location, GLfloat v0, GLfloat v1);
		typedef void (APIENTRYP GL_SetUniformFloat3Proc)         (GLint location, GLfloat v0, GLfloat v1, GLfloat v2);
		typedef void (APIENTRYP GL_SetUniformFloat4Proc)         (GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3);
		typedef void (APIENTRYP GL_SetUniformFloatVProc)         (GLint location, GLsizei count, const GLfloat* value);
		typedef void (APIENTRYP GL_GetUniformFloatVProc)         (GLuint program, GLint location, GLfloat *params);
		typedef void (APIENTRYP GL_SetUniformInt1Proc)           (GLint location, GLint v0);
		typedef void (APIENTRYP GL_SetUniformInt2Proc)           (GLint location, GLint v0, GLint v1);
		typedef void (APIENTRYP GL_SetUniformInt3Proc)           (GLint location, GLint v0, GLint v1, GLint v2);
		typedef void (APIENTRYP GL_SetUniformInt4Proc)           (GLint location, GLint v0, GLint v1, GLint v2, GLint v3);
		typedef void (APIENTRYP GL_SetUniformIntVProc)           (GLint location, GLsizei count, const GLint* value);
		typedef void (APIENTRYP GL_GetUniformIntVProc)           (GLuint program, GLint location, GLint *params);
		typedef void (APIENTRYP GL_SetUniformMatrixProc)         (GLint location, GLsizei count, GLboolean transpose, const GLfloat* value);
		typedef void (APIENTRYP GL_GetActiveUniformProc)         (GLuint program, GLuint index, GLsizei bufSize, GLsizei* length, GLint* size, GLenum* type, GLchar* name);

		/* Vertex attribute */
		typedef void (APIENTRYP GL_BindAttributeLocationProc)       (GLuint program, GLuint index, const GLchar* name);
		typedef void (APIENTRYP GL_EnableVertexAttributeArrayProc)  (GLuint);
		typedef void (APIENTRYP GL_DisableVertexAttributeArrayProc) (GLuint);
		typedef void (APIENTRYP GL_VertexAttributePointerProc)      (GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const GLvoid* pointer);

		/* Framebuffer object */
		typedef void (APIENTRYP GL_GenerateFramebuffersProc) (GLsizei n, GLuint* framebuffers);
		typedef void (APIENTRYP GL_DeleteFramebuffersProc)   (GLsizei n, const GLuint* framebuffers);
		typedef void (APIENTRYP GL_BindFramebufferProc)      (GLenum target, GLuint framebuffer);
		typedef void (APIENTRYP GL_FramebufferTexture2DProc) (GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level);
		typedef void (APIENTRYP GL_BlitFramebufferProc)      (GLint srcX0, GLint srcY0, GLint srcX1, GLint srcY1, GLint dstX0, GLint dstY0, GLint dstX1, GLint dstY1, GLbitfield mask, GLenum filter);

		/* Vertex array object */
		typedef void (APIENTRYP GL_GenerateVertexArraysProc) (GLsizei n, GLuint* arrays);
		typedef void (APIENTRYP GL_DeleteVertexArraysProc)   (GLsizei n, const GLuint* arrays);
		typedef void (APIENTRYP GL_BindVertexArrayProc)      (GLuint array);

		/* GLES only */
		typedef void (APIENTRYP GL_ReleaseShaderCompilerProc) (void);

		#define GL_330_FUN \
			/*   | in OpenGL namespace name   | Proc Signature Name               | OpenGL func name */ \
			/* Etc */ \
			GL_FUN(GetError,                    GL_GetErrorProc,                    glGetError) \
			GL_FUN(ClearColor,                  GL_ClearColorProc,                  glClearColor) \
			GL_FUN(Clear,                       GL_ClearProc,                       glClear) \
			GL_FUN(GetString,                   GL_GetStringProc,                   glGetString) \
			GL_FUN(GetIntegerV,                 GL_GetIntegerVProc,                 glGetIntegerv) \
			GL_FUN(PixelStoreI,                 GL_PixelStoreIProc,                 glPixelStorei) \
			GL_FUN(ReadPixels,                  GL_ReadPixelsProc,                  glReadPixels) \
			GL_FUN(Enable,                      GL_EnableProc,                      glEnable) \
			GL_FUN(Disable,                     GL_DisableProc,                     glDisable) \
			GL_FUN(Scissor,                     GL_ScissorProc,                     glScissor) \
			GL_FUN(Viewport,                    GL_ViewportProc,                    glViewport) \
			GL_FUN(BlendFunc,                   GL_BlendFuncProc,                   glBlendFunc) \
			GL_FUN(BlendFuncSeparate,           GL_BlendFuncSeparateProc,           glBlendFuncSeparate) \
			GL_FUN(BlendEquation,               GL_BlendEquationProc,               glBlendEquation) \
			GL_FUN(DrawElements,                GL_DrawElementsProc,                glDrawElements) \
			/* Texture */ \
			GL_FUN(GenerateTextures,            GL_GenerateTexturesProc,            glGenTextures) \
			GL_FUN(DeleteTextures,              GL_DeleteTexturesProc,              glDeleteTextures) \
			GL_FUN(BindTexture,                 GL_BindTextureProc,                 glBindTexture) \
			GL_FUN(TextureImage2D,              GL_TextureImage2DProc,              glTexImage2D) \
			GL_FUN(TextureSubImage2D,           GL_TextureSubImage2DProc,           glTexSubImage2D) \
			GL_FUN(TextureParameterI,           GL_TextureParameterIProc,           glTexParameteri) \
			GL_FUN(ActiveTexture,               GL_ActiveTextureProc,               glActiveTexture) \
			GL_FUN(GenerateMipmap,              GL_GenerateMipmapProc,              glGenerateMipmap) \
			/* Buffer object */ \
			GL_FUN(GenerateBuffers,             GL_GenerateBuffersProc,             glGenBuffers) \
			GL_FUN(DeleteBuffers,               GL_DeleteBuffersProc,               glDeleteBuffers) \
			GL_FUN(BindBuffer,                  GL_BindBufferProc,                  glBindBuffer) \
			GL_FUN(BufferData,                  GL_BufferDataProc,                  glBufferData) \
			GL_FUN(BufferSubData,               GL_BufferSubDataProc,               glBufferSubData) \
			/* Shader */ \
			GL_FUN(CreateShader,                GL_CreateShaderProc,                glCreateShader) \
			GL_FUN(DeleteShader,                GL_DeleteShaderProc,                glDeleteShader) \
			GL_FUN(SetShaderSource,             GL_ShaderSourceProc,                glShaderSource) \
			GL_FUN(CompileShader,               GL_CompileShaderProc,               glCompileShader) \
			GL_FUN(AttachShader,                GL_AttachShaderProc,                glAttachShader) \
			GL_FUN(GetShaderIV,                 GL_GetShaderIVProc,                 glGetShaderiv) \
			GL_FUN(GetShaderInfoLog,            GL_GetShaderInfoLogProc,            glGetShaderInfoLog) \
			/* Program */ \
			GL_FUN(CreateProgram,               GL_CreateProgramProc,               glCreateProgram) \
			GL_FUN(DeleteProgram,               GL_DeleteProgramProc,               glDeleteProgram) \
			GL_FUN(UseProgram,                  GL_UseProgramProc,                  glUseProgram) \
			GL_FUN(LinkProgram,                 GL_LinkProgramProc,                 glLinkProgram) \
			GL_FUN(GetProgramIV,                GL_GetProgramIVProc,                glGetProgramiv) \
			GL_FUN(GetProgramInfoLog,           GL_GetProgramInfoLogProc,           glGetProgramInfoLog) \
			/* Uniform */ \
			GL_FUN(GetUniformLocation,          GL_GetUniformLoacationProcProc,     glGetUniformLocation) \
			GL_FUN(SetUniformFloat1,            GL_SetUniformFloat1Proc,            glUniform1f) \
			GL_FUN(SetUniformFloat2,            GL_SetUniformFloat2Proc,            glUniform2f) \
			GL_FUN(SetUniformFloat3,            GL_SetUniformFloat3Proc,            glUniform3f) \
			GL_FUN(SetUniformFloat4,            GL_SetUniformFloat4Proc,            glUniform4f) \
			GL_FUN(SetUnifromFloat1V,           GL_SetUniformFloatVProc,            glUniform1fv) \
			GL_FUN(SetUnifromFloat2V,           GL_SetUniformFloatVProc,            glUniform2fv) \
			GL_FUN(SetUnifromFloat3V,           GL_SetUniformFloatVProc,            glUniform3fv) \
			GL_FUN(SetUnifromFloat4V,           GL_SetUniformFloatVProc,            glUniform4fv) \
			GL_FUN(GetUniformFloatV,            GL_GetUniformFloatVProc,            glGetUniformfv) \
			GL_FUN(SetUniformInt1,              GL_SetUniformInt1Proc,              glUniform1i) \
			GL_FUN(SetUniformInt2,              GL_SetUniformInt2Proc,              glUniform2i) \
			GL_FUN(SetUniformInt3,              GL_SetUniformInt3Proc,              glUniform3i) \
			GL_FUN(SetUniformInt4,              GL_SetUniformInt4Proc,              glUniform4i) \
			GL_FUN(SetUnifromInt1V,             GL_SetUniformIntVProc,              glUniform1iv) \
			GL_FUN(SetUnifromInt2V,             GL_SetUniformIntVProc,              glUniform2iv) \
			GL_FUN(SetUnifromInt3V,             GL_SetUniformIntVProc,              glUniform3iv) \
			GL_FUN(SetUnifromInt4V,             GL_SetUniformIntVProc,              glUniform4iv) \
			GL_FUN(GetUniformIntV,              GL_GetUniformIntVProc,              glGetUniformiv) \
			GL_FUN(SetUniformMatrix2x2,         GL_SetUniformMatrixProc,            glUniformMatrix2fv) \
			GL_FUN(SetUniformMatrix2x3,         GL_SetUniformMatrixProc,            glUniformMatrix2x3fv) \
			GL_FUN(SetUniformMatrix2x4,         GL_SetUniformMatrixProc,            glUniformMatrix2x4fv) \
			GL_FUN(SetUniformMatrix3x2,         GL_SetUniformMatrixProc,            glUniformMatrix3x2fv) \
			GL_FUN(SetUniformMatrix3x3,         GL_SetUniformMatrixProc,            glUniformMatrix3fv) \
			GL_FUN(SetUniformMatrix3x4,         GL_SetUniformMatrixProc,            glUniformMatrix3x4fv) \
			GL_FUN(SetUniformMatrix4x2,         GL_SetUniformMatrixProc,            glUniformMatrix4x2fv) \
			GL_FUN(SetUniformMatrix4x3,         GL_SetUniformMatrixProc,            glUniformMatrix4x3fv) \
			GL_FUN(SetUniformMatrix4x4,         GL_SetUniformMatrixProc,            glUniformMatrix4fv) \
			GL_FUN(GetActiveUniform,            GL_GetActiveUniformProc,            glGetActiveUniform) \
			/* Vertex attribute */ \
			GL_FUN(BindAttributeLocation,       GL_BindAttributeLocationProc,       glBindAttribLocation) \
			GL_FUN(EnableVertexAttributeArray,  GL_EnableVertexAttributeArrayProc,  glEnableVertexAttribArray) \
			GL_FUN(DisableVertexAttributeArray, GL_DisableVertexAttributeArrayProc, glDisableVertexAttribArray) \
			GL_FUN(VertexAttributePointer,      GL_VertexAttributePointerProc,      glVertexAttribPointer)
		
		#define GL_ES_30_FUN \
			GL_FUN(ReleaseShaderCompiler, GL_ReleaseShaderCompilerProc, glReleaseShaderCompiler)
		
		#define GL_FBO_FUN \
			/* Framebuffer object */ \
			GL_FUN(GenerateFramebuffers, GL_GenerateFramebuffersProc, glGenFramebuffers) \
			GL_FUN(DeleteFramebuffers,   GL_DeleteFramebuffersProc,   glDeleteFramebuffers) \
			GL_FUN(BindFramebuffer,      GL_BindFramebufferProc,      glBindFramebuffer) \
			GL_FUN(FramebufferTexture2D, GL_FramebufferTexture2DProc, glFramebufferTexture2D)
		
		#define GL_FBO_BLIT_FUN \
			GL_FUN(BlitFramebuffer, GL_BlitFramebufferProc, glBlitFramebuffer)
		
		#define GL_VAO_FUN \
			/* Vertex array object */ \
			GL_FUN(GenerateVertexArrays, GL_GenerateVertexArraysProc, glGenVertexArrays) \
			GL_FUN(DeleteVertexArrays,   GL_DeleteVertexArraysProc,   glDeleteVertexArrays) \
			GL_FUN(BindVertexArray,      GL_BindVertexArrayProc,      glBindVertexArray)
			
		#define GL_DEBUG_KHR_FUN \
			GL_FUN(DebugMessageCallback, GL_DebugMessageCallbackProc, glDebugMessageCallback)
		
		#define GL_FUN(name, type, glName) inline type name = nullptr;
			GL_330_FUN
			GL_ES_30_FUN
			GL_FBO_FUN
			GL_FBO_BLIT_FUN
			GL_VAO_FUN
			GL_DEBUG_KHR_FUN

		inline void initGLFunctions();

		static void SetBool(GLenum state, const bool mode) noexcept{
			mode ? OpenGL::Enable(state) : OpenGL::Disable(state);
		}
	}
}
#endif
