/*
** gl-meta.cpp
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

#include <stddef.h>

#include "gl-meta.h"
#include "gl-fun.h"

namespace Render{
	namespace GLMeta{
		static void vaoBindRes(VAO &vao){
			VBO::bind(vao.vbo);
			IBO::bind(vao.ibo);
			for(size_t i = 0; i < vao.attrCount; ++i){
				const GLVertexAttribute &va = vao.attr[i];
				OpenGL::EnableVertexAttributeArray(va.index);
				OpenGL::VertexAttributePointer(va.index, va.size, va.type, GL_FALSE, vao.vertSize, va.offset);
			}
		}

		void vaoInit(VAO &vao, bool keepBound){
			if(OpenGL::VAO_Enabled){
				OpenGL::GenerateVertexArrays(1, &vao.nativeVAO);
				OpenGL::BindVertexArray(vao.nativeVAO);
				vaoBindRes(vao);
				if(!keepBound){
					OpenGL::BindVertexArray(0);
				}
			}else{
				if(keepBound){
					VBO::bind(vao.vbo);
					IBO::bind(vao.ibo);
				}
			}
		}

		void vaoFini(VAO &vao){
			if(OpenGL::VAO_Enabled){
				OpenGL::DeleteVertexArrays(1, &vao.nativeVAO);
			}
		}

		void vaoBind(VAO &vao){
			if(OpenGL::VAO_Enabled){
				OpenGL::BindVertexArray(vao.nativeVAO);
			}else{
				vaoBindRes(vao);
			}
		}

		void vaoUnbind(VAO &vao){
			if(OpenGL::VAO_Enabled){
				OpenGL::BindVertexArray(0);
			}else{
				for(size_t i = 0; i < vao.attrCount; ++i){
					OpenGL::DisableVertexAttributeArray(vao.attr[i].index);
				}

				VBO::unbind();
				IBO::unbind();
			}
		}
	}
}
#endif
