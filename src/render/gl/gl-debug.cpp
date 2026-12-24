/*
** gl-debug.cpp
**
** This file is part of mkxp.
**
** Copyright (C) 2013 Jonas Kulla <Nyocurio@gmail.com>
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

#include "gl-debug.h"
#include "logger.h"
#include "gl-fun.h"
#include "gl-fun.h"
#include <algorithm>

namespace Render{
	struct GLDebugLoggerPrivate{
		~GLDebugLoggerPrivate(){}
	};

	static void APIENTRY arbDebugFunc(GLenum, GLenum, GLuint, GLenum severity, GLsizei, const GLchar* message, const void* userParam) {
		GLDebugLoggerPrivate *p = static_cast<GLDebugLoggerPrivate*>(const_cast<void*>(userParam));
		if(severity != GL_DEBUG_SEVERITY_HIGH_ARB)
			return;
		Log(message);
	}

	GLDebugLogger::GLDebugLogger(const char *filename){
		p = new GLDebugLoggerPrivate();
		if(OpenGL::DebugMessageCallback){
			OpenGL::DebugMessageCallback(arbDebugFunc, p);
		}else{
			Warn_Log("No OpenGL debug extensions found");
		}
	}

	GLDebugLogger::~GLDebugLogger(){
		delete p;
	}
}
#endif
