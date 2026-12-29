#pragma once
//#ifdef RENDER_GPU

#include "render/irender.h"

struct SDL_GPUDevice;

namespace Render{
	class GPUShader;

	class GPURender : public IRender{
	public:
		GPURender();
		~GPURender() {}

		void beginFrame();
		void endFrame();

		int maxTextureSize() const;
		bool repeatNpotSupported() const;
		const char *apiName() const;

		IShader* createShader(const char* name, const unsigned char* vert, int vertSize, const unsigned char* frag, int fragSize);

		TexHandle createTexture(int w, int h, PixelFormat fmt);
		void resizeTexture(TexHandle tex, int w, int h, PixelFormat fmt);
		void destroyTexture(TexHandle tex);
		void bindTexture(TexHandle tex);
		void unbindTexture();
		void setTextureSmooth(TexHandle tex, const bool smooth);
		void setTextureRepeat(TexHandle tex, const bool repeat);
		void uploadTexture(TexHandle tex, int w, int h, const void *pixels, PixelFormat fmt);
		void uploadTextureRect(TexHandle tex, int x, int y, int w, int h, const void *pixels, PixelFormat fmt);
		void uploadTextureRect(TexHandle tex, int dstX, int dstY, int w, int h, SDL_Surface *src, int srcX, int srcY);
		
		RenderTarget createRenderTarget(const int w, const int h);
		void resizeRenderTarget(RenderTarget &target, const int w, const int h);
		void destroyRenderTarget(RenderTarget &target);
		void bindRenderTarget(const RenderTarget &target);
		void bindScreenTarget();
		void clear();
		void readPixels(const RenderTarget &target, int w, int h, void *out);

		GeometryHandle createGeometry(VertexLayout layout);
		void destroyGeometry(GeometryHandle geom);
		void allocGeometry(GeometryHandle geom, size_t bytes, GeometryUsage usage);
		void uploadGeometry(GeometryHandle geom, size_t bytes, const void *data, GeometryUsage usage);
		void uploadGeometryRange(GeometryHandle geom, size_t offset, size_t bytes, const void *data);
		void ensureQuadIndices(size_t quadCount);
		void drawQuads(GeometryHandle geom, size_t firstQuad, size_t quadCount);

		void beginBlit(const RenderTarget &target);
		void beginBlitScreen(const Vec2i &size);
		void blitSource(const RenderTarget &source);
		void blitRect(const IntRect &src, const Vec2i &dstPos);
		void blitRect(const IntRect &src, const IntRect &dst, const bool smooth);
		void endBlit();
		
		void swapWindow(SDL_Window *window);
		void suspendContext(SDL_Window *window);
		void resumeContext(SDL_Window *window);
		
		void setVsync(bool value);
		void setHDR(bool value);
	protected:
		void applyViewport();
		void applyBlend();
		void applyBlendMode();
		void applyScissorTest();
		void applyScissor();
		void applyClearColor();

		void bindShader(GPUShader* shader);
		friend class GPUShader;
	private:
		const char* driverName;

		struct TextureInfo{
			SDL_GPUTexture* texture;
			int width, height;
			bool smooth, repeat;

			TextureInfo(SDL_GPUTexture* texture, int width, int height)
			: texture(texture), width(width), height(height),
				smooth(false), repeat(false){};
		};
		// binary mask index where: 0b01 - smooth, 0b10 - repeat
		SDL_GPUSampler* samplers[4];
		TextureInfo* bindedTexture;

		std::vector<TextureInfo*> textures;
		std::vector<TextureInfo*> renderTargets;
		std::vector<Geometry*> geometries;
		
		void beginBlitTo(FboHandle fbo, const Vec2i &size);

		// other trash
		SDL_Window* window;
		SDL_GPUDevice* device;
		
		SDL_GPUTexture* bindedGPUTexture;
		SDL_GPURenderPass* renderPass;
		SDL_GPUCommandBuffer* commandBuffer;

		SDL_GPUPresentMode vSyncMode;
		SDL_GPUSwapchainComposition compositionMode;

		GPUShader* bindedShader;
	};
}
//#endif
