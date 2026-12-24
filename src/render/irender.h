#pragma once
#include <SDL3/SDL_stdinc.h>
#include <string>
#include <stack>

#include "etc.h"
#include "config.h"
#include "renderhandles.h"

struct SDL_Surface;
struct SDL_Window;

namespace Render{
	class IShader;
	class Material;

	enum class PixelFormat : Uint8{
		RGBA,
		Luminance
	};

	enum class GeometryUsage : Uint8{
		Static,
		Dynamic
	};

	class IRender{
	public:
		virtual ~IRender() {}

		virtual void beginFrame() = 0;
		virtual void endFrame() = 0;

		/* shaders and materials */
		virtual IShader* createShader(const char* name, const unsigned char* vert, int vertSize, const unsigned char* frag, int fragSize) = 0;
		Material* createMaterial(const char* materialName, const char* shaderName);
		bool hasShader(const char* shaderName);
		bool hasMaterial(const char* materialName);
		IShader* getShader(const char* shaderName);
		Material* getMaterial(const char* materialName);
		void deleteShader(const char* shaderName);
		void deleteMaterial(const char* materialName);

		/* some info */
		virtual int maxTextureSize() const = 0;
		virtual bool repeatNpotSupported() const = 0;
		virtual const char* apiName() const = 0;

		/* textures */
		virtual TexHandle createTexture(int w, int h, PixelFormat fmt = PixelFormat::RGBA) = 0;
		virtual void resizeTexture(TexHandle tex, int w, int h, PixelFormat fmt = PixelFormat::RGBA) = 0;
		virtual void destroyTexture(TexHandle tex) = 0;
		virtual void bindTexture(TexHandle tex) = 0;
		virtual void unbindTexture() = 0;
		virtual void setTextureSmooth(TexHandle tex, bool smooth) = 0;
		virtual void setTextureRepeat(TexHandle tex, bool repeat) = 0;
		virtual void uploadTexture(TexHandle tex, int w, int h, const void* pixels, PixelFormat fmt = PixelFormat::RGBA) = 0;
		virtual void uploadTextureRect(TexHandle tex, int x, int y, int w, int h, const void* pixels, PixelFormat fmt = PixelFormat::RGBA) = 0;
		virtual void uploadTextureRect(TexHandle tex, int dstX, int dstY, int w, int h, SDL_Surface* src, int srcX, int srcY) = 0;

		/* render targets */
		virtual RenderTarget createRenderTarget(int w, int h) = 0;
		virtual void resizeRenderTarget(RenderTarget& target, int w, int h) = 0;
		virtual void destroyRenderTarget(RenderTarget& target) = 0;
		virtual void bindRenderTarget(const RenderTarget& target) = 0;
		virtual void bindScreenTarget() = 0;
		virtual void clear() = 0;
		virtual void readPixels(const RenderTarget& arget, int w, int h, void* out) = 0;

		/* render stack */
		void pushViewport(const IntRect& rect);
		void popViewport();
		
		void pushBlend(bool enabled);
		void popBlend();

		void pushBlendMode(BlendMode mode);
		void popBlendMode();
		
		void pushScissorTest(bool enabled);
		void popScissorTest();

		void pushScissor(const IntRect& rect);
		void popScissor();
		void intersectScissor(const IntRect& rect);
		const IntRect& getScissor();
		
		void pushClearColor(const Vec4& color);
		void popClearColor();

		/* geometry */
		
		virtual GeometryHandle createGeometry(VertexLayout layout) = 0;
		virtual void destroyGeometry(GeometryHandle geom) = 0;
		virtual void allocGeometry(GeometryHandle geom, size_t bytes, GeometryUsage usage) = 0;
		virtual void uploadGeometry(GeometryHandle geom, size_t bytes, const void* data, GeometryUsage usage) = 0;
		virtual void uploadGeometryRange(GeometryHandle geom, size_t offset, size_t bytes, const void* data) = 0;
		virtual void ensureQuadIndices(size_t quadCount) = 0;
		virtual void drawQuads(GeometryHandle geom, size_t firstQuad, size_t quadCount) = 0;
		
		/* some blit meow */
		virtual void beginBlit(const RenderTarget& target) = 0;
		virtual void beginBlitScreen(const Vec2i& size) = 0;
		virtual void blitSource(const RenderTarget& source) = 0;
		virtual void blitRect(const IntRect&src, const Vec2i& dstPos) = 0;
		virtual void blitRect(const IntRect&src, const IntRect& dst, bool smooth = false) = 0;
		virtual void endBlit() = 0;

		virtual void swapWindow(SDL_Window* window) = 0;
		virtual void suspendContext(SDL_Window* window) = 0;
		virtual void resumeContext(SDL_Window* window) = 0;

		virtual void setVsync(bool value) = 0;
		virtual void setHDR(bool value) = 0;
	protected:
		// neket, plz replace this to robin map, im to lazy and stupid :3
		std::unordered_map<std::string, std::shared_ptr<IShader>> shaders;
		std::unordered_map<std::string, std::shared_ptr<Material>> materials;

		// render stacks
		std::stack<IntRect> stackViewport;
		std::stack<bool> stackBlend;
		std::stack<BlendMode> stackBlendMode;
		std::stack<bool> stackScissorTest;
		std::stack<IntRect> stackScissor;
		std::stack<Vec4> stackClearColor;

		virtual void applyViewport() = 0;
		virtual void applyBlend() = 0;
		virtual void applyBlendMode() = 0;
		virtual void applyScissorTest() = 0;
		virtual void applyScissor() = 0;
		virtual void applyClearColor() = 0;

		void initBuiltInShaders();
	};

	class IRenderContext{
	public:
		virtual ~IRenderContext() {}
	};

	Uint64 renderWindowFlags(std::string &backend_name);
	void setupRenderWindowAttributes(std::string &backend_name);
	bool probeRenderBackend(SDL_Window *window, std::string &backend_name);
	IRenderContext *createRenderContext(SDL_Window *window, std::string &backend_name);

	IRender *createRender(std::string &backend_name);
	IRender &activeRender();
	void setActiveRender(IRender *render);
}