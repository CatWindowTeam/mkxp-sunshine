/*
** shader.cpp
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
	#include <vector>
	#include <format>
	#include <iterator>

	#include "shader.h"
	#include "sharedstate.h"
	#include "render/gl/glrender.h"
	#include "render/shadercompiler.h"
	#include "exception.h"
	#include "logger.h"
	#include "meow.h"
	#include "graphics.h"
	
	#include "common.h.xxd"

namespace Render{
	#define GET_UNIFORM_LOCATION(uniformName) \
		OpenGL::GetUniformLocation(program, uniformName); \
		if (uniformLoc == -1){ \
			Error_Log("OpenGL: Unknown uniform \"", uniformName, "\" in shader ", name, " (vert ", vertName, ", frag ", fragName, ")"); \
			return; \
		}

	static void printShaderLog(GLuint shader){
		GLint logLength;
		OpenGL::GetShaderIV(shader, GL_INFO_LOG_LENGTH, &logLength);
	
		std::string SDL_log(logLength, '\0');
		OpenGL::GetShaderInfoLog(shader, SDL_log.size(), 0, &SDL_log[0]);
	
		Log("GL Shader: ", SDL_log);
	}

	static void printProgramLog(GLuint program){
		GLint logLength;
		OpenGL::GetProgramIV(program, GL_INFO_LOG_LENGTH, &logLength);
	
		std::string SDL_log(logLength, '\0');
		OpenGL::GetProgramInfoLog(program, SDL_log.size(), 0, &SDL_log[0]);
	
		Log("GL Program: ", SDL_log);
	}

	GLShader::GLShader(const char* name) : textureUnitIndex(0){
		OpenGL::GetIntegerV(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS, &maxTextureUnits);
		vertShader = OpenGL::CreateShader(GL_VERTEX_SHADER);
		fragShader = OpenGL::CreateShader(GL_FRAGMENT_SHADER);
		program = OpenGL::CreateProgram();

		IShader::name = name;
	}

	GLShader::~GLShader(){
		OpenGL::UseProgram(0);
		OpenGL::DeleteProgram(program);
		OpenGL::DeleteShader(vertShader);
		OpenGL::DeleteShader(fragShader);
	}

	static void setupShaderSource(GLuint shader, GLenum type, const char *body, int bodySize){
		static const char fragDefine[] = "#define FRAGMENT_SHADER\n";
	
		const GLchar *shaderSrc[4];
		GLint shaderSrcSize[4];
		size_t i = 0;
	
		if (type == GL_FRAGMENT_SHADER){
			shaderSrc[i] = fragDefine;
			shaderSrcSize[i] = sizeof(fragDefine)-1;
			++i;
		}
	
		shaderSrc[i] = (const GLchar*) shader_common_h;
		shaderSrcSize[i] = shader_common_h_len;
		++i;
	
		shaderSrc[i] = (const GLchar*) body;
		shaderSrcSize[i] = bodySize;
		++i;
	
		OpenGL::SetShaderSource(shader, i, shaderSrc, shaderSrcSize);
	}

	static VariantValue getUniformValue(GLuint program, GLenum type, GLint location){
		switch (type) {
    	    case GL_BOOL:
			{
				GLint value;
				OpenGL::GetUniformIntV(program, location, &value);
				return value == GL_TRUE;
			}

    	    case GL_INT:{
				GLint value;
				OpenGL::GetUniformIntV(program, location, &value);
				return value;
			}

    	    case GL_FLOAT:
			{
				GLfloat value;
				OpenGL::GetUniformFloatV(program, location, &value);
				return value;
			}

    	    case GL_FLOAT_VEC2:{
				GLfloat value[2];
				OpenGL::GetUniformFloatV(program, location, value);
				return Vec2(value[0], value[1]);
			}

    	    case GL_INT_VEC2:{
				GLint value[2];
				OpenGL::GetUniformIntV(program, location, value);
				return Vec2i(value[0], value[1]);
			}

    	    case GL_FLOAT_VEC3:{
				GLfloat value[3];
				OpenGL::GetUniformFloatV(program, location, value);
				return Vec3(value[0], value[1], value[2]);
			}

    	    case GL_INT_VEC3:{
				GLint value[3];
				OpenGL::GetUniformIntV(program, location, value);
				return Vec3i(value[0], value[1], value[2]);
			}

    	    case GL_FLOAT_VEC4:{
				GLfloat value[4];
				OpenGL::GetUniformFloatV(program, location, value);
				return Vec4(value[0], value[1], value[2], value[3]);
			}

    	    case GL_INT_VEC4:{
				GLint value[4];
				OpenGL::GetUniformIntV(program, location, value);
				return Vec4i(value[0], value[1], value[2], value[3]);
			}

    	    case GL_FLOAT_MAT2:{
				Matrix2x2 matrix;
				OpenGL::GetUniformFloatV(program, location, matrix.values);
				return matrix;
			}

    	    case GL_FLOAT_MAT2x3:{
				Matrix2x3 matrix;
				OpenGL::GetUniformFloatV(program, location, matrix.values);
				return matrix;
			}

    	    case GL_FLOAT_MAT2x4:{
				Matrix2x4 matrix;
				OpenGL::GetUniformFloatV(program, location, matrix.values);
				return matrix;
			}

    	    case GL_FLOAT_MAT3x2:{
				Matrix3x2 matrix;
				OpenGL::GetUniformFloatV(program, location, matrix.values);
				return matrix;
			}

    	    case GL_FLOAT_MAT3:{
				Matrix3x3 matrix;
				OpenGL::GetUniformFloatV(program, location, matrix.values);
				return matrix;
			}

    	    case GL_FLOAT_MAT3x4:{
				Matrix3x4 matrix;
				OpenGL::GetUniformFloatV(program, location, matrix.values);
				return matrix;
			}

    	    case GL_FLOAT_MAT4x2:{
				Matrix4x2 matrix;
				OpenGL::GetUniformFloatV(program, location, matrix.values);
				return matrix;
			}

    	    case GL_FLOAT_MAT4x3:{
				Matrix4x3 matrix;
				OpenGL::GetUniformFloatV(program, location, matrix.values);
				return matrix;
			}

    	    case GL_FLOAT_MAT4:{
				Matrix4x4 matrix;
				OpenGL::GetUniformFloatV(program, location, matrix.values);
				return matrix;
			}

    	    default:
    	        throw Exception("OpenGL: Unsupported uniform type: ", type);
    	}
	}

	void GLShader::init(std::vector<uint32_t>& vert, std::vector<uint32_t>& frag) {
		std::string vertGLSL = ShaderCompiler::convertSPIRV2GLSL(vert);
		std::string fragGLSL = ShaderCompiler::convertSPIRV2GLSL(frag);

		GLint success;
		/* Compile vertex shader */
		setupShaderSource(vertShader, GL_VERTEX_SHADER, vertGLSL.data(), vert.size());
		OpenGL::CompileShader(vertShader);
		OpenGL::GetShaderIV(vertShader, GL_COMPILE_STATUS, &success);
		if (!success){
			printShaderLog(vertShader);
			throw Exception("GLSL: An error occured while compiling vertex shader ", vertName, " in shader ", name);
		}
	
		/* Compile fragment shader */
		setupShaderSource(fragShader, GL_FRAGMENT_SHADER, fragGLSL.data(), vert.size());
		OpenGL::CompileShader(fragShader);
	
		OpenGL::GetShaderIV(fragShader, GL_COMPILE_STATUS, &success);
	
		if (!success){
			printShaderLog(fragShader);
			throw Exception("GLSL: An error occured while compiling fragment shader ", fragName, " in shader ", name);
		}
	
		/* Link shader program */
		OpenGL::AttachShader(program, vertShader);
		OpenGL::AttachShader(program, fragShader);
	
		OpenGL::BindAttributeLocation(program, static_cast<GLuint>(VertexAttributeType::Position), "position");
		OpenGL::BindAttributeLocation(program, static_cast<GLuint>(VertexAttributeType::TexCoord), "texCoord");
		OpenGL::BindAttributeLocation(program, static_cast<GLuint>(VertexAttributeType::Color), "color");
	
		OpenGL::LinkProgram(program);
	
		OpenGL::GetProgramIV(program, GL_LINK_STATUS, &success);
		if (!success){
			printProgramLog(program);
			throw Exception("GLSL: An error occured while linking program in shader ", name, " (vertex ", vertName, ", fragment ", fragName, ")");
		}
		
		GLint maxLength = 0;
		OpenGL::GetProgramIV(program, GL_ACTIVE_UNIFORM_MAX_LENGTH, &maxLength);

		GLint uniformCount = 0;
		OpenGL::GetProgramIV(program, GL_ACTIVE_UNIFORMS, &uniformCount);

		std::vector<GLchar> nameBuffer(maxLength);
		
		for (GLint uniformIndex = 0; uniformIndex < uniformCount; ++uniformIndex) {
		    GLsizei length = 0;
		    GLint size = 0;
		    GLenum type = 0;

		    OpenGL::GetActiveUniform(program, uniformIndex, maxLength, &length, &size, &type, nameBuffer.data());

			std::string name = std::string(nameBuffer.data(), length);

			if (size > 1 && name.ends_with(']')){
				while(name.back() != '[')
					name.pop_back();
				
				for (size_t uniformElement = 0; uniformElement < size; uniformElement++)
				{
					std::string elementName = name;
    				std::format_to(std::back_inserter(elementName), "{}]", uniformElement);
					
					GLint uniformLoc = OpenGL::GetUniformLocation(program, elementName.c_str()); \
					if (uniformLoc == -1){
						Error_Log("OpenGL: Unknown uniform \"", elementName, "\" in shader ", name, " (vert ", vertName, ", frag ", fragName, ")");
						continue;
					}
					defaultValues[elementName] = getUniformValue(program, type, uniformLoc);
				}
				
			}
			else{
				GLint uniformLoc = GET_UNIFORM_LOCATION(name.c_str());
				defaultValues[name] = getUniformValue(program, type, uniformLoc);
			}
		}
	}

	void GLShader::reset(){
    	for (const auto& [name, value] : defaultValues){
    	    std::visit([&](const auto& v){
    	        auto dv = v;
    	        setUniform(name.c_str(), dv);
    	    }, value);
    	}
	}

    void GLShader::setUniform(const char* uniformName, bool value){
		GLint uniformLoc = GET_UNIFORM_LOCATION(uniformName);
		OpenGL::SetUniformInt1(uniformLoc, value ? GL_TRUE : GL_FALSE);
	}

    void GLShader::setUniform(const char* uniformName, int value){
		GLint uniformLoc = GET_UNIFORM_LOCATION(uniformName);
		OpenGL::SetUniformInt1(uniformLoc, value);
	}

    void GLShader::setUniform(const char* uniformName, float value){
		GLint uniformLoc = GET_UNIFORM_LOCATION(uniformName);
		OpenGL::SetUniformFloat1(uniformLoc, value);
	}

    //void GLShader::setUniform(char* name, double value);
    void GLShader::setUniform(const char* uniformName, const Vec2& value){
		GLint uniformLoc = GET_UNIFORM_LOCATION(uniformName);
		OpenGL::SetUniformFloat2(uniformLoc, value.x, value.y);
	}

	void GLShader::setUniform(const char* uniformName, const Vec2i& value){
		GLint uniformLoc = GET_UNIFORM_LOCATION(uniformName);
		OpenGL::SetUniformInt2(uniformLoc, value.x, value.y);
	}

    void GLShader::setUniform(const char* uniformName, const Vec3& value){
		GLint uniformLoc = GET_UNIFORM_LOCATION(uniformName);
		OpenGL::SetUniformFloat3(uniformLoc, value.x, value.y, value.z);
	}

	void GLShader::setUniform(const char* uniformName, const Vec3i& value){
		GLint uniformLoc = GET_UNIFORM_LOCATION(uniformName);
		OpenGL::SetUniformInt3(uniformLoc, value.x, value.y, value.z);
	}
	
    void GLShader::setUniform(const char* uniformName, const Vec4& value){
		GLint uniformLoc = GET_UNIFORM_LOCATION(uniformName);
		OpenGL::SetUniformFloat4(uniformLoc, value.x, value.y, value.z, value.w);
	}

	void GLShader::setUniform(const char* uniformName, const Vec4i& value){
		GLint uniformLoc = GET_UNIFORM_LOCATION(uniformName);
		OpenGL::SetUniformInt4(uniformLoc, value.x, value.y, value.z, value.w);
	}

    void GLShader::setUniform(const char* uniformName, const TexHandle& texture){
		if (textureUnitIndex >= maxTextureUnits){
			Error_Log("OpenGL: Maximum number of texture units reached (", textureUnitIndex + 1, "/", maxTextureUnits ,"), texture cannot be applied to uniform");
			textureUnitIndex++;
			return;
		}

		GLint uniformLoc = GET_UNIFORM_LOCATION(uniformName);
		GLenum texUnit = GL_TEXTURE0 + textureUnitIndex;
		OpenGL::ActiveTexture(texUnit);
		OpenGL::BindTexture(GL_TEXTURE_2D, texture.id);
		if (textureUnitIndex == 0)
			TEX::bound() = texture.id;
		OpenGL::SetUniformInt1(uniformLoc, textureUnitIndex);
		OpenGL::ActiveTexture(GL_TEXTURE0);
		textureUnitIndex++;
	}

	#define MATRIX_UNIFORM(matSize) \
    	void GLShader::setUniform(const char* uniformName, const Matrix##matSize& matrix){ \
			GLint uniformLoc = GET_UNIFORM_LOCATION(uniformName); \
			OpenGL::SetUniformMatrix##matSize(uniformLoc, 1, GL_FALSE, matrix.values); \
		}

	MATRIX_UNIFORM(2x2)
	MATRIX_UNIFORM(2x3)
	MATRIX_UNIFORM(2x4)
	MATRIX_UNIFORM(3x2)
	MATRIX_UNIFORM(3x3)
	MATRIX_UNIFORM(3x4)
	MATRIX_UNIFORM(4x2)
	MATRIX_UNIFORM(4x3)
	MATRIX_UNIFORM(4x4)

	#undef MATRIX_UNIFORM

	void GLShader::bind() {
		textureUnitIndex = 0;
		OpenGL::UseProgram(program);
	}

	#undef GET_UNIFORM_LOCATION
}
#endif
