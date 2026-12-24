#ifdef RENDER_GL_MKXP

#include <assert.h>
#include <limits>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_surface.h>

#include "glrender.h"
#include "render/backends.h"
#include "render/renderstats.h"
#include "render/shadercompiler.h"
#include "gl-fun.h"
#include "gl-util.h"
#include "config.h"
#include "exception.h"
#ifndef NDEBUG
	#include "gl-debug.h"
#endif
#include "quad.h"
#include "logger.h"
#include "shader.h"

namespace Render{
	static TEX::ID glTex(TexHandle h) noexcept{
		return TEX::ID(h.id);
	}

	static FBO::ID glFbo(FboHandle h) noexcept{
		return FBO::ID(h.id);
	}

	static GLenum glFormat(PixelFormat fmt){
		return fmt == PixelFormat::Luminance ? GL_LUMINANCE : GL_RGBA;
	}

	static GLint glInternalFormat(PixelFormat fmt){
		return fmt == PixelFormat::Luminance ? GL_LUMINANCE8 : GL_RGBA16F;
	}

	#define attrOffset(type, mem) ((const GLvoid*) offsetof(type, mem))

	static const GLVertexAttribute SimpleAttribs[] ={
		{ static_cast<GLuint>(VertexAttributeType::Position), 2, GL_FLOAT, attrOffset(SVertex, pos)    },
		{ static_cast<GLuint>(VertexAttributeType::TexCoord), 2, GL_FLOAT, attrOffset(SVertex, texPos) }
	};

	static const GLVertexAttribute ColorAttribs[] ={
		{ static_cast<GLuint>(VertexAttributeType::Color),    4, GL_FLOAT, attrOffset(CVertex, color) },
		{ static_cast<GLuint>(VertexAttributeType::Position), 2, GL_FLOAT, attrOffset(CVertex, pos)   }
	};

	static const GLVertexAttribute FullAttribs[] ={
		{ static_cast<GLuint>(VertexAttributeType::Color),    4, GL_FLOAT, attrOffset(Vertex, color)  },
		{ static_cast<GLuint>(VertexAttributeType::Position), 2, GL_FLOAT, attrOffset(Vertex, pos)    },
		{ static_cast<GLuint>(VertexAttributeType::TexCoord), 2, GL_FLOAT, attrOffset(Vertex, texPos) }
	};

	static void fillVertexData(GLMeta::VAO &vao, VertexLayout layout){
		switch (layout){
			case VertexLayout::Simple :
				vao.attr      = SimpleAttribs;
				vao.attrCount = sizeof(SimpleAttribs) / sizeof(SimpleAttribs[0]);
				vao.vertSize  = sizeof(SVertex);
				break;
			case VertexLayout::Color :
				vao.attr      = ColorAttribs;
				vao.attrCount = sizeof(ColorAttribs) / sizeof(ColorAttribs[0]);
				vao.vertSize  = sizeof(CVertex);
				break;
			case VertexLayout::Full :
				vao.attr      = FullAttribs;
				vao.attrCount = sizeof(FullAttribs) / sizeof(FullAttribs[0]);
				vao.vertSize  = sizeof(Vertex);
				break;
		}
	}

	static GLenum glUsage(GeometryUsage usage){
		return usage == GeometryUsage::Dynamic ? GL_DYNAMIC_DRAW : GL_STATIC_DRAW;
	}

	GLRender::GLRender() : context(SDL_GL_GetCurrentContext()){
		setActiveRender(this);
		OpenGL::PixelStoreI(GL_UNPACK_ALIGNMENT, 1);
		quadIbo = IBO::gen();
		ensureQuadIndices(1);
		if (OpenGL::ReleaseShaderCompiler)
			OpenGL::ReleaseShaderCompiler();

		initBuiltInShaders();

		OpenGL::GetIntegerV(GL_MAX_TEXTURE_SIZE, &maxTexSize);

		simpleShader = getShader("Simple");
	}

	GLRender::~GLRender(){
		IBO::del(quadIbo);
		setActiveRender(0);
	}

	IShader* GLRender::createShader(const char* name, const unsigned char* vert, int vertSize, const unsigned char* frag, int fragSize){
    	if (hasShader(name))
    	    throw Exception("Unable to create shader, shader \"", name, "\" already exists");
		
		std::string vertStr((const char*)vert, vertSize);
		std::vector<uint32_t> vertSPIRV = ShaderCompiler::compile(vertStr.c_str(), SDL_SHADERCROSS_SHADERSTAGE_VERTEX);
		std::string fragStr((const char*)frag, fragSize);
		std::vector<uint32_t> fragSPIRV = ShaderCompiler::compile(fragStr.c_str(), SDL_SHADERCROSS_SHADERSTAGE_FRAGMENT);

		GLShader shader(name);
		shader.init(vertSPIRV, fragSPIRV);
		shaders.emplace(name, std::move(shader));
	}

	int GLRender::maxTextureSize() const{
		return maxTexSize;
	}

	const char *GLRender::apiName() const{
		return "opengl";
	}

	bool GLRender::repeatNpotSupported() const{
		return OpenGL::NpotRepeat_Enabled;
	}

	TexHandle GLRender::createTexture(int w, int h, PixelFormat fmt){
		TEX::ID id = TEX::gen();
		TEX::bind(id);
		TEX::setRepeat(false);
		TEX::setSmooth(false);
		OpenGL::TextureImage2D(GL_TEXTURE_2D, 0, glInternalFormat(fmt), w, h, 0, glFormat(fmt), GL_UNSIGNED_BYTE, 0);
		return TexHandle(id.gl);
	}

	void GLRender::resizeTexture(TexHandle tex, int w, int h, PixelFormat fmt){
		TEX::bind(glTex(tex));
		OpenGL::TextureImage2D(GL_TEXTURE_2D, 0, glInternalFormat(fmt), w, h, 0, glFormat(fmt), GL_UNSIGNED_BYTE, 0);
	}

	void GLRender::destroyTexture(TexHandle tex){
		TEX::del(glTex(tex));
	}

	void GLRender::bindTexture(TexHandle tex){
		TEX::bind(glTex(tex));
	}

	void GLRender::unbindTexture(){
		TEX::unbind();
	}

	void GLRender::setTextureSmooth(TexHandle tex, const bool smooth){
		TEX::bind(glTex(tex));
		TEX::setSmooth(smooth);
	}

	void GLRender::setTextureRepeat(TexHandle tex, const bool repeat){
		TEX::bind(glTex(tex));
		TEX::setRepeat(repeat);
	}

	void GLRender::uploadTexture(TexHandle tex, int w, int h, const void *pixels, PixelFormat fmt){
		renderStatsUpload((size_t) w * h * (fmt == PixelFormat::RGBA ? 4 : 1));
		TEX::bind(glTex(tex));
		OpenGL::TextureImage2D(GL_TEXTURE_2D, 0, glInternalFormat(fmt), w, h, 0, glFormat(fmt), GL_UNSIGNED_BYTE, pixels);
	}

	void GLRender::uploadTextureRect(TexHandle tex, int x, int y, int w, int h, const void *pixels, PixelFormat fmt){
		renderStatsUpload((size_t) w * h * (fmt == PixelFormat::RGBA ? 4 : 1));
		TEX::bind(glTex(tex));
		TEX::uploadSubImage(x, y, w, h, pixels, glFormat(fmt));
	}

	void GLRender::uploadTextureRect(TexHandle tex, int dstX, int dstY, int w, int h, SDL_Surface *src, int srcX, int srcY){
		renderStatsUpload((size_t) w * h * 4);
		TEX::bind(glTex(tex));
		if (OpenGL::UnpackSubImage_Enabled){
			OpenGL::PixelStoreI(GL_UNPACK_ROW_LENGTH, src->w);
			OpenGL::PixelStoreI(GL_UNPACK_SKIP_PIXELS, srcX);
			OpenGL::PixelStoreI(GL_UNPACK_SKIP_ROWS, srcY);
			TEX::uploadSubImage(dstX, dstY, w, h, src->pixels, GL_RGBA);
			OpenGL::PixelStoreI(GL_UNPACK_ROW_LENGTH, 0);
			OpenGL::PixelStoreI(GL_UNPACK_SKIP_PIXELS, 0);
			OpenGL::PixelStoreI(GL_UNPACK_SKIP_ROWS, 0);
		}else{
			SDL_Surface *tmp = SDL_CreateSurface(w, h, src->format);
			SDL_Rect srcRect = { srcX, srcY, w, h };
			SDL_BlitSurface(src, &srcRect, tmp, 0);
			TEX::uploadSubImage(dstX, dstY, w, h, tmp->pixels, GL_RGBA);
			SDL_DestroySurface(tmp);
		}
	}

	RenderTarget GLRender::createRenderTarget(const int w, const int h){
		TEXFBO obj;
		TEXFBO::init(obj);
		TEXFBO::allocEmpty(obj, w, h);
		TEXFBO::linkFBO(obj);
		RenderTarget target;
		target.tex = TexHandle(obj.tex.gl);
		target.fbo = FboHandle(obj.fbo.gl);
		target.width = obj.width;
		target.height = obj.height;
		return target;
	}

	void GLRender::resizeRenderTarget(RenderTarget &target, const int w, const int h){
		TEX::bind(glTex(target.tex));
		TEX::allocEmpty(w, h);
		target.width = w;
		target.height = h;
	}

	void GLRender::destroyRenderTarget(RenderTarget &target){
		FBO::del(glFbo(target.fbo));
		TEX::del(glTex(target.tex));
	}

	void GLRender::bindRenderTarget(const RenderTarget &target){
		FBO::bind(glFbo(target.fbo));
	}

	void GLRender::bindScreenTarget(){
		FBO::unbind();
	}

	void GLRender::clear(){
		FBO::clear();
	}

	void GLRender::readPixels(const RenderTarget &target, int w, int h, void *out){
		FBO::bind(glFbo(target.fbo));
		pushViewport(IntRect(0, 0, w, h));
		OpenGL::ReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, out);
		popViewport();
	}
	
	void GLRender::applyViewport(){
		const IntRect& value = stackViewport.top();
		OpenGL::Viewport(value.x, value.y, value.w, value.h);
	}

	void GLRender::applyBlend(){
		OpenGL::SetBool(GL_BLEND, stackBlend.top());
	}

	void GLRender::applyBlendMode(){
		BlendMode value = stackBlendMode.top();
		switch (value){
			case BlendMode::Normal :
				OpenGL::BlendEquation(GL_FUNC_ADD);
				OpenGL::BlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA,
				                          GL_ONE,       GL_ONE_MINUS_SRC_ALPHA);
				break;
			case BlendMode::Add :
				OpenGL::BlendEquation(GL_FUNC_ADD);
				OpenGL::BlendFuncSeparate(GL_SRC_ALPHA, GL_ONE,
				                          GL_ONE,       GL_ONE);
				break;
			case BlendMode::Substract :
				OpenGL::BlendEquation(GL_FUNC_REVERSE_SUBTRACT);
				OpenGL::BlendFuncSeparate(GL_SRC_ALPHA, GL_ONE,
				                          GL_ZERO,      GL_ONE);
				break;
			case BlendMode::Multiply :
				OpenGL::BlendEquation(GL_FUNC_ADD);
				OpenGL::BlendFuncSeparate(GL_DST_COLOR, GL_ZERO,
				                          GL_ZERO,      GL_ONE);
				break;
			case BlendMode::NormalKeepAlpha :
				OpenGL::BlendEquation(GL_FUNC_ADD);
				OpenGL::BlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA,
		    		                      GL_ZERO,      GL_ONE);
				break;
			case BlendMode::AddKeepAlpha :
				OpenGL::BlendEquation(GL_FUNC_ADD);
				OpenGL::BlendFuncSeparate(GL_ONE,       GL_ONE,
				                          GL_ZERO,      GL_ONE);
				break;
			case BlendMode::SubstractKeepAlpha :
				OpenGL::BlendEquation(GL_FUNC_REVERSE_SUBTRACT);
				OpenGL::BlendFuncSeparate(GL_ONE,       GL_ONE,
				                          GL_ZERO,      GL_ONE);
				break;
		}
	}

	void GLRender::applyScissorTest(){
		OpenGL::SetBool(GL_SCISSOR_TEST, stackScissorTest.top());
	}
	void GLRender::applyScissor(){
		const IntRect& value = stackScissor.top();
		OpenGL::Scissor(value.x, value.y, value.w, value.h);
	}
	void GLRender::applyClearColor(){
		const Vec4& value = stackClearColor.top();
		OpenGL::Scissor(value.x, value.y, value.z, value.w);
	}

	GeometryHandle GLRender::createGeometry(VertexLayout layout){
		Geometry geom;
		geom.vbo = VBO::gen();
		fillVertexData(geom.vao, layout);
		geom.vao.vbo = geom.vbo;
		geom.vao.ibo = quadIbo;
		GLMeta::vaoInit(geom.vao);
	
		Uint32 index;
		if (freeGeometries.empty()){
			geometries.push_back(geom);
			index = geometries.size();
		}else{
			index = freeGeometries.back();
			freeGeometries.pop_back();
			geometries[index-1] = geom;
		}
	
		return GeometryHandle(index);
	}

	void GLRender::destroyGeometry(GeometryHandle geom){
		Geometry &g = geometries[geom.id-1];
		GLMeta::vaoFini(g.vao);
		VBO::del(g.vbo);
		freeGeometries.push_back(geom.id);
	}

	void GLRender::allocGeometry(GeometryHandle geom, size_t bytes, GeometryUsage usage){
		VBO::bind(geometries[geom.id-1].vbo);
		VBO::allocEmpty(bytes, glUsage(usage));
		VBO::unbind();
	}

	void GLRender::uploadGeometry(GeometryHandle geom, size_t bytes, const void *data, GeometryUsage usage){
		VBO::bind(geometries[geom.id-1].vbo);
		VBO::uploadData(bytes, data, glUsage(usage));
		VBO::unbind();
	}

	void GLRender::uploadGeometryRange(GeometryHandle geom, size_t offset, size_t bytes, const void *data){
		VBO::bind(geometries[geom.id-1].vbo);
		VBO::uploadSubData(offset, bytes, data);
		VBO::unbind();
	}

	void GLRender::ensureQuadIndices(size_t quadCount){
		assert(quadCount*6 < std::numeric_limits<Uint16>::max());
		if (quadIndices.size() >= quadCount*6)
			return;
	
		size_t startInd = quadIndices.size() / 6;
		quadIndices.reserve(quadCount*6);
		for (size_t i = startInd; i < quadCount; ++i){
			static const Uint16 indTemp[] = { 0, 1, 2, 2, 3, 0 };
			for (size_t j = 0; j < 6; ++j)
				quadIndices.push_back(i * 4 + indTemp[j]);
		}
	
		IBO::bind(quadIbo);
		IBO::uploadData(quadIndices.size() * sizeof(Uint16), quadIndices.data());
		IBO::unbind();
	}

	void GLRender::drawQuads(GeometryHandle geom, size_t firstQuad, size_t quadCount){
		GLMeta::VAO &vao = geometries[geom.id-1].vao;
		GLMeta::vaoBind(vao);

		++renderStats.drawCalls;
		renderStats.vertices += quadCount * 4;
		const char *offset = (const char*) 0 + firstQuad * 6 * sizeof(Uint16);
		OpenGL::DrawElements(GL_TRIANGLES, quadCount * 6, GL_UNSIGNED_SHORT, offset);
		GLMeta::vaoUnbind(vao);
	}

	void GLRender::beginBlitTo(FboHandle fbo, const Vec2i &size){
		FBO::bind(glFbo(fbo));
		pushViewport(IntRect(0, 0, size.x, size.y));

		simpleShader->bind();
		simpleShader->reset();
		simpleShader->setUniform("translation", Vec2());
	}

	void GLRender::beginBlit(const RenderTarget &target){
		beginBlitTo(target.fbo, Vec2i(target.width, target.height));
	}

	void GLRender::beginBlitScreen(const Vec2i &size){
		beginBlitTo(FboHandle(0), size);
	}

	void GLRender::blitSource(const RenderTarget &source){
		simpleShader->setUniform("texSizeInv", Vec2(1.f / source.width, 1.f / source.height));
		TEX::bind(glTex(source.tex));
	}

	void GLRender::blitRect(const IntRect &src, const Vec2i &dstPos){
		blitRect(src, IntRect(dstPos.x, dstPos.y, src.w, src.h), false);
	}

	void GLRender::blitRect(const IntRect &src, const IntRect &dst, const bool smooth){
		if (smooth)
			TEX::setSmooth(true);
	
		pushBlend(false);
		Quad &quad = shState->gpQuad();
		quad.setTexPosRect(src, dst);
		quad.draw();
		popBlend();
		if (smooth)
			TEX::setSmooth(false);
	}

	void GLRender::endBlit(){
		popViewport();
	}

	void GLRender::swapWindow(SDL_Window *window){
		renderStatsBeginSwap();
		SDL_GL_SwapWindow(window);
		renderStatsEndSwap();
	}

	void GLRender::suspendContext(SDL_Window *window){
		SDL_GL_MakeCurrent(window, 0);
	}

	void GLRender::resumeContext(SDL_Window *window){
		SDL_GL_MakeCurrent(window, static_cast<SDL_GLContext>(context));
	}

	void GLRender::setVsync(bool value){
		if(value){
			//if adaptive VSync unavible, we use default vsync
			if(!SDL_GL_SetSwapInterval(-1)){
				SDL_GL_SetSwapInterval(1);
			}
		}else{
			SDL_GL_SetSwapInterval(0);
		}
	}

	class GLRenderContext final : public IRenderContext{
	public:
		GLRenderContext(SDL_Window *window) : context(SDL_GL_CreateContext(window)){
			if (!context)
				throw Exception("Failed to create OpenGL context");
	
			try{
				OpenGL::initGLFunctions();
			}catch(...){
				SDL_GL_DestroyContext(context);
				throw;
			}
	
			if (!conf.enableBlitting)
				OpenGL::BlitFramebuffer = 0;
	
			OpenGL::ClearColor(0, 0, 0, 1);
			OpenGL::Clear(GL_COLOR_BUFFER_BIT);
			SDL_GL_SwapWindow(window);
	
			#ifndef NDEBUG
				debugLogger.reset(new GLDebugLogger);
			#endif
		}
	
		~GLRenderContext(){
			#ifndef NDEBUG
				debugLogger.reset();
			#endif
			SDL_GL_DestroyContext(context);
		}
	
	private:
		SDL_GLContext context;
		#ifndef NDEBUG
			std::unique_ptr<GLDebugLogger> debugLogger;
		#endif
	};

	void glSetupWindowAttributes(){
		#ifndef NDEBUG
			SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);
		#endif
	}

	IRenderContext *createGLRenderContext(SDL_Window *window){
		return new GLRenderContext(window);
	}

	IRender *createGLRender(){
		return new GLRender();
	}

	bool glProbe(SDL_Window *window){
		SDL_GLContext probe = SDL_GL_CreateContext(window);
		if (!probe){
			return false;
		}

		SDL_GL_DestroyContext(probe);
		return true;
	}
}
#endif
