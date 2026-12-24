/*
** gl-fun.cpp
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

#ifdef RENDER_GL_MKXP

#include <SDL3/SDL_video.h>

#include "gl-fun.h"
#include "exception.h"
#include "logger.h"

namespace Render{
	typedef const GLubyte* (APIENTRYP _PFNGLGETSTRINGIPROC) (GLenum, GLuint);
	#define GL_FUN(name, type, glName) \
		OpenGL::name = (OpenGL::type) SDL_GL_GetProcAddress(#glName);

	void initGLFunctions(){
		#define EXT_SUFFIX ""
		GL_330_FUN;

		//https://github.com/elizagamedev/mkxp-oneshot/blob/master/src/main.cpp
		Log("OpenGL Vendor: ", OpenGL::GetString(GL_VENDOR));
		Log("OpenGL Renderer: ", OpenGL::GetString(GL_RENDERER));
		Log("OpenGL Version: ", OpenGL::GetString(GL_VERSION));
		
		GLint major = 0;
		GLint minor = 0;
		OpenGL::GetIntegerV(GL_MAJOR_VERSION, &major);
		OpenGL::GetIntegerV(GL_MINOR_VERSION, &minor);

		if(major < 3 || (major == 3 && minor < 3))
			throw Exception("At least OpenGL 3.3 is required");

		/* FBO entrypoints */
		if(SDL_GL_ExtensionSupported("GL_ARB_framebuffer_object")){
			#undef EXT_SUFFIX
			#define EXT_SUFFIX ""
			GL_FBO_FUN;
			GL_FBO_BLIT_FUN;
		}
		else if(SDL_GL_ExtensionSupported("GL_EXT_framebuffer_object")){
			#undef EXT_SUFFIX
			#define EXT_SUFFIX "EXT"
			GL_FBO_FUN;
			if(SDL_GL_ExtensionSupported("GL_EXT_framebuffer_blit")){
				GL_FBO_BLIT_FUN;
			}
		}
		else
			throw Exception("No FBO support available");

		/* VAO entrypoints */
		if(SDL_GL_ExtensionSupported("GL_ARB_vertex_array_object")){
			#undef EXT_SUFFIX
			#define EXT_SUFFIX ""
			GL_VAO_FUN;
			OpenGL::VAO_Enabled = true;
		}
		else if(SDL_GL_ExtensionSupported("GL_APPLE_vertex_array_object")){
			#undef EXT_SUFFIX
			#define EXT_SUFFIX "APPLE"
			GL_VAO_FUN;
			OpenGL::VAO_Enabled = true;
		}
		else if(SDL_GL_ExtensionSupported("GL_OES_vertex_array_object")){
			#undef EXT_SUFFIX
			#define EXT_SUFFIX "OES"
			GL_VAO_FUN;
			OpenGL::VAO_Enabled = true;
		}

		/* Debug callback entrypoints */
		if(SDL_GL_ExtensionSupported("GL_KHR_debug")){
			#undef EXT_SUFFIX
			#define EXT_SUFFIX ""
			GL_DEBUG_KHR_FUN;
		}
		else if(SDL_GL_ExtensionSupported("GL_ARB_debug_output")){
			#undef EXT_SUFFIX
			#define EXT_SUFFIX "ARB"
			GL_DEBUG_KHR_FUN;
		}

		/* Misc caps */
		if(SDL_GL_ExtensionSupported("GL_EXT_unpack_subimage"))
			OpenGL::UnpackSubImage_Enabled = true;	

		if(SDL_GL_ExtensionSupported("GL_OES_texture_npot"))
			OpenGL::NpotRepeat_Enabled = true;
	}
}
#endif
