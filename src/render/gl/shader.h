/*
** shader.h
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

#pragma once

#ifdef RENDER_GL_MKXP
#include "etc-internal.h"
#include "render/irender.h"
#include "gl-util.h"
#include "render/ishader.h"

namespace Render{
	class GLRender;
	
	class GLShader : IShader{
	public:
		std::unordered_map<std::string, VariantValue>& getDefaultValues();
		
		void reset();
		void setUniform(const char* name, bool value);
		void setUniform(const char* name, int value);
		void setUniform(const char* name, float value);
		void setUniform(const char* name, const Vec2& value);
		void setUniform(const char* name, const Vec2i& value);
		void setUniform(const char* name, const Vec3& value);
		void setUniform(const char* name, const Vec3i& value);
		void setUniform(const char* name, const Vec4& value);
		void setUniform(const char* name, const Vec4i& value);
    	void setUniform(const char* name, const TexHandle& texture);
    	void setUniform(const char* name, const Matrix2x2& value);
    	void setUniform(const char* name, const Matrix2x3& value);
    	void setUniform(const char* name, const Matrix2x4& value);
    	void setUniform(const char* name, const Matrix3x2& value);
    	void setUniform(const char* name, const Matrix3x3& value);
    	void setUniform(const char* name, const Matrix3x4& value);
    	void setUniform(const char* name, const Matrix4x2& value);
    	void setUniform(const char* name, const Matrix4x3& value);
    	void setUniform(const char* name, const Matrix4x4& value);
		
		void bind();
	protected:
		GLShader(const char* name);
		~GLShader();

    	void init(std::vector<uint32_t>& vert, std::vector<uint32_t>& frag);
		
		friend class GLRender;

	private:
		GLuint vertShader, fragShader;
		GLuint program;

		GLint maxTextureUnits;
		GLuint textureUnitIndex;

    	std::unordered_map<std::string, VariantValue> defaultValues;

	};
}
#endif
