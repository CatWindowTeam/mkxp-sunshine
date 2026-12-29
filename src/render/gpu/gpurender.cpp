//#ifdef RENDER_GPU
#include <SDL3/SDL_gpu.h>

#include "gpurender.h"
#include "render/backends.h"
#include "render/renderstats.h"
#include "render/shadercompiler.h"
#include "exception.h"
#include "logger.h"
#include "sharedstate.h"
#include "shader.h"

namespace Render{
	static SDL_GPUTextureFormat pixelFormat(PixelFormat fmt){
		return fmt == PixelFormat::Luminance ? SDL_GPU_TEXTUREFORMAT_R8_UNORM : SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;
	}

	GPURender::GPURender() : window(shState->sdlWindow()), device(createdDevice), vSyncMode(SDL_GPU_PRESENTMODE_VSYNC), compositionMode(SDL_GPU_SWAPCHAINCOMPOSITION_SDR){
		driverName = SDL_GetGPUDeviceDriver(device);
		//driverName = driverName ? driverName : "Unknown";

		SDL_GPUSamplerCreateInfo createInfo{};

		createInfo.min_filter =
		createInfo.mag_filter = SDL_GPUFilter::SDL_GPU_FILTER_NEAREST;
		createInfo.address_mode_u =
		createInfo.address_mode_v =
		createInfo.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
		samplers[0b00] = SDL_CreateGPUSampler(device, &createInfo);
		
		createInfo.min_filter =
		createInfo.mag_filter = SDL_GPUFilter::SDL_GPU_FILTER_LINEAR;
		createInfo.address_mode_u =
		createInfo.address_mode_v =
		createInfo.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
		samplers[0b01] = SDL_CreateGPUSampler(device, &createInfo);

		createInfo.min_filter =
		createInfo.mag_filter = SDL_GPUFilter::SDL_GPU_FILTER_NEAREST;
		createInfo.address_mode_u =
		createInfo.address_mode_v =
		createInfo.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
		samplers[0b10] = SDL_CreateGPUSampler(device, &createInfo);

		createInfo.min_filter =
		createInfo.mag_filter = SDL_GPUFilter::SDL_GPU_FILTER_LINEAR;
		createInfo.address_mode_u =
		createInfo.address_mode_v =
		createInfo.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
		samplers[0b11] = SDL_CreateGPUSampler(device, &createInfo);
	}

	GPURender::~GPURender(){
		setActiveRender(0);
		for(TextureInfo* info : textures){
			SDL_ReleaseGPUTexture(device, info->texture);
			delete info;
		}
		for(TextureInfo* info : renderTargets){
			SDL_ReleaseGPUTexture(device, info->texture);
			delete info;
		}
		SDL_ReleaseGPUSampler(device, samplers[0b00]);
		SDL_ReleaseGPUSampler(device, samplers[0b01]);
		SDL_ReleaseGPUSampler(device, samplers[0b10]);
		SDL_ReleaseGPUSampler(device, samplers[0b11]);
		SDL_WaitForGPUIdle(device);
	}

	void GPURender::beginFrame(){
		if (renderPass){
			SDL_EndGPURenderPass(renderPass);
			renderPass = nullptr;
		}

		if (commandBuffer)
			throw Exception("SDL-GPU: Double beginFrame");

		commandBuffer = SDL_AcquireGPUCommandBuffer(device);
	}

	void GPURender::endFrame(){
		if (!commandBuffer)
			throw Exception("SDL-GPU: Attempt to finish frame without having started it");
		
		if (renderPass)
			SDL_EndGPURenderPass(renderPass);
		renderPass = nullptr;
		SDL_SubmitGPUCommandBuffer(commandBuffer);
		commandBuffer = nullptr;
	}

	int GPURender::maxTextureSize() const{
		return 16384;
	}

	bool GPURender::repeatNpotSupported() const{
		return true;
	}

	const char* GPURender::apiName() const{
		return driverName;
	}

	#pragma region Shaders

	IShader* GPURender::createShader(const char* name, const unsigned char* vert, int vertSize, const unsigned char* frag, int fragSize){
		if (hasShader(name))
			throw Exception("Unable to create shader, shader \"", name, "\" already exists");
		
		std::string vertStr((const char*)vert, vertSize);
		std::vector<uint32_t> vertSPIRV = ShaderCompiler::compile(vertStr.c_str(), SDL_SHADERCROSS_SHADERSTAGE_VERTEX);
		std::string fragStr((const char*)frag, fragSize);
		std::vector<uint32_t> fragSPIRV = ShaderCompiler::compile(fragStr.c_str(), SDL_SHADERCROSS_SHADERSTAGE_FRAGMENT);

		GPUShader shader(name, this, device);
		shader.init(vertSPIRV, fragSPIRV);
		shaders.emplace(name, std::move(shader));
	}
	#pragma endregion

	#pragma region Textures

	TexHandle GPURender::createTexture(int w, int h, PixelFormat fmt){
		SDL_GPUTextureCreateInfo createInfo{};
		createInfo.type = SDL_GPU_TEXTURETYPE_2D;
		createInfo.format = pixelFormat(fmt);
		createInfo.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
		createInfo.width = w;
		createInfo.height = h;
		createInfo.layer_count_or_depth = 1;
		createInfo.num_levels = 1;
		createInfo.props = 0;

		SDL_GPUTexture* texture = SDL_CreateGPUTexture(device, &createInfo);
		
		if (!texture)
			throw Exception("SDL-GPU: Failed to create texture: ", SDL_GetError());

		auto freeTexture = std::ranges::find(textures, nullptr);
		size_t index = std::distance(textures.begin(), freeTexture);

		if (freeTexture != textures.end())
			textures[index] = new TextureInfo(texture, w, h);
		else
			textures.push_back(new TextureInfo(texture, w, h));
		
		return TexHandle(index);
	}

	void GPURender::resizeTexture(TexHandle tex, int w, int h, PixelFormat fmt){
		TextureInfo* oldTexture = textures[tex.id];
		if (!oldTexture)
			throw Exception("SDL-GPU: Failed to resize texture: texture doesn't exists");

		SDL_GPUTextureCreateInfo createInfo{};
		createInfo.type = SDL_GPU_TEXTURETYPE_2D;
		createInfo.format = pixelFormat(fmt);
		createInfo.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
		createInfo.width = w;
		createInfo.height = h;
		createInfo.layer_count_or_depth = 1;
		createInfo.num_levels = 1;
		createInfo.props = 0;

		SDL_GPUTexture* newTexture = SDL_CreateGPUTexture(device, &createInfo);
		
		if (!newTexture)
			throw Exception("SDL-GPU: Failed to resize texture: ", SDL_GetError());

		SDL_GPUTextureLocation source{};
		source.texture = oldTexture->texture;
		source.mip_level = 0;
		source.layer = 0;
		source.x = 0;
		source.y = 0;
		source.z = 0;
		
		SDL_GPUTextureLocation destination{};
		destination.texture = newTexture;
		destination.mip_level = 0;
		destination.layer = 0;
		destination.x = 0;
		destination.y = 0;
		destination.z = 0;

		SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass(commandBuffer);
		SDL_CopyGPUTextureToTexture(copyPass, &source, &destination, SDL_min(w, oldTexture->width), SDL_min(h, oldTexture->height), 1, false);
		SDL_EndGPUCopyPass(copyPass);

		textures[tex.id] = new TextureInfo(newTexture, w, h);
		SDL_ReleaseGPUTexture(device, oldTexture->texture);
		delete oldTexture;
	}

	void GPURender::destroyTexture(TexHandle tex){
		TextureInfo* texture = textures[tex.id];
		if (!texture)
			throw Exception("SDL-GPU: Failed to destroy texture: texture already destroyed");
		
		SDL_ReleaseGPUTexture(device, texture->texture);
		delete texture;
		textures[tex.id] = nullptr;
	}

	void GPURender::bindTexture(TexHandle tex){
		// TODO: add out-of-bounds and nullptr proteсtion;
		bindedTexture = textures[tex.id];
	}

	void GPURender::unbindTexture(){
		bindedTexture = nullptr;
	}

	void GPURender::setTextureSmooth(TexHandle tex, const bool smooth){
		textures[tex.id]->smooth = smooth;
	}

	void GPURender::setTextureRepeat(TexHandle tex, const bool repeat){
		textures[tex.id]->repeat = repeat;
	}

	void GPURender::uploadTexture(TexHandle tex, int w, int h, const void *pixels, PixelFormat fmt){
		size_t fmtSize = (fmt == PixelFormat::RGBA ? 4 : 1);
		renderStatsUpload((size_t) w * h * fmtSize);
		TextureInfo* texture = textures[tex.id];
		if (!texture)
			throw Exception("SDL-GPU: Failed to upload texture: texture doesn't exists");

		SDL_GPUTransferBufferCreateInfo transferInfo{};
		transferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
		transferInfo.size = w * h * fmtSize;

		SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(device, &transferInfo);
		void* mapped = SDL_MapGPUTransferBuffer(device, transfer, false);
		SDL_memcpy(mapped, pixels, transferInfo.size);
		SDL_UnmapGPUTransferBuffer(device, transfer);

		SDL_GPUTextureTransferInfo source{};
		source.transfer_buffer = transfer;
		source.offset = 0;
		source.pixels_per_row = w;
		source.rows_per_layer = h;

		SDL_GPUTextureRegion destination{};
		destination.texture = texture->texture;
		destination.w = w;
		destination.h = h;
		destination.d = 1;

		SDL_GPUCopyPass* pass = SDL_BeginGPUCopyPass(commandBuffer);
		SDL_UploadToGPUTexture(pass, &source, &destination, false);
		SDL_EndGPUCopyPass(pass);

		SDL_ReleaseGPUTransferBuffer(device, transfer);
	}

	void GPURender::uploadTextureRect(TexHandle tex, int x, int y, int w, int h, const void *pixels, PixelFormat fmt){
		size_t fmtSize = (fmt == PixelFormat::RGBA ? 4 : 1);
		renderStatsUpload((size_t) w * h * fmtSize);
		TextureInfo* texture = textures[tex.id];
		if (!texture)
			throw Exception("SDL-GPU: Failed to upload texture: texture doesn't exists");

		SDL_GPUTransferBufferCreateInfo transferInfo{};
		transferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
		transferInfo.size = w * h * fmtSize;

		SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(device, &transferInfo);
		void* mapped = SDL_MapGPUTransferBuffer(device, transfer, false);
		SDL_memcpy(mapped, pixels, transferInfo.size);
		SDL_UnmapGPUTransferBuffer(device, transfer);

		SDL_GPUTextureTransferInfo source{};
		source.transfer_buffer = transfer;
		source.offset = 0;
		source.pixels_per_row = w;
		source.rows_per_layer = h;

		SDL_GPUTextureRegion destination{};
		destination.texture = texture->texture;
		destination.x = x;
		destination.y = y;
		destination.w = w;
		destination.h = h;
		destination.d = 1;

		SDL_GPUCopyPass* pass = SDL_BeginGPUCopyPass(commandBuffer);
		SDL_UploadToGPUTexture(pass, &source, &destination, false);
		SDL_EndGPUCopyPass(pass);

		SDL_ReleaseGPUTransferBuffer(device, transfer);
	}

	void GPURender::uploadTextureRect(TexHandle tex, int dstX, int dstY, int w, int h, SDL_Surface *src, int srcX, int srcY){
		renderStatsUpload((size_t) w * h * 4);
		TextureInfo* texture = textures[tex.id];
		if (!texture)
			throw Exception("SDL-GPU: Failed to upload texture: texture doesn't exists");

		SDL_GPUTransferBufferCreateInfo transferInfo{};
		transferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
		transferInfo.size = w * h * 4;

		SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(device, &transferInfo);
		void* mapped = SDL_MapGPUTransferBuffer(device, transfer, false);
		SDL_memcpy(mapped, src->pixels, transferInfo.size);
		SDL_UnmapGPUTransferBuffer(device, transfer);

		SDL_GPUTextureTransferInfo source{};
		source.transfer_buffer = transfer;
		source.offset = (srcY * src->w + srcX) * 4;
		source.pixels_per_row = w;
		source.rows_per_layer = h;

		SDL_GPUTextureRegion destination{};
		destination.texture = texture->texture;
		destination.x = dstX;
		destination.y = dstY;
		destination.w = w;
		destination.h = h;
		destination.d = 1;

		SDL_GPUCopyPass* pass = SDL_BeginGPUCopyPass(commandBuffer);
		SDL_UploadToGPUTexture(pass, &source, &destination, false);
		SDL_EndGPUCopyPass(pass);

		SDL_ReleaseGPUTransferBuffer(device, transfer);
	}

	#pragma endregion

	#pragma region RenderTarget

	RenderTarget GPURender::createRenderTarget(const int w, const int h){
		SDL_GPUTextureCreateInfo createInfo{};
		createInfo.type = SDL_GPU_TEXTURETYPE_2D;
		createInfo.format = pixelFormat(PixelFormat::RGBA);
		createInfo.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
		createInfo.width = w;
		createInfo.height = h;
		createInfo.layer_count_or_depth = 1;
		createInfo.num_levels = 1;
		createInfo.props = 0;

		SDL_GPUTexture* texture = SDL_CreateGPUTexture(device, &createInfo);
		
		if (!texture)
			throw Exception("SDL-GPU: Failed to create texture: ", SDL_GetError());

		auto freeTexture = std::ranges::find(renderTargets, nullptr);
		size_t index = std::distance(renderTargets.begin(), freeTexture);

		if (freeTexture != renderTargets.end())
			renderTargets[index] = new TextureInfo(texture, w, h);
		else
			renderTargets.push_back(new TextureInfo(texture, w, h));
		
		RenderTarget renderTarget;
		renderTarget.tex.id = index;
		renderTarget.fbo.id = 0;
		renderTarget.width = w;
		renderTarget.height = w;

		return renderTarget;
	}

	void GPURender::resizeRenderTarget(RenderTarget &target, const int w, const int h){
		TextureInfo* oldTexture = renderTargets[target.tex.id];
		if (!oldTexture)
			throw Exception("SDL-GPU: Failed to resize texture: texture doesn't exists");

		SDL_GPUTextureCreateInfo createInfo{};
		createInfo.type = SDL_GPU_TEXTURETYPE_2D;
		createInfo.format = pixelFormat(PixelFormat::RGBA);
		createInfo.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
		createInfo.width = w;
		createInfo.height = h;
		createInfo.layer_count_or_depth = 1;
		createInfo.num_levels = 1;
		createInfo.props = 0;

		SDL_GPUTexture* newTexture = SDL_CreateGPUTexture(device, &createInfo);
		
		if (!newTexture)
			throw Exception("SDL-GPU: Failed to resize texture: ", SDL_GetError());

		SDL_GPUTextureLocation source{};
		source.texture = oldTexture->texture;
		source.mip_level = 0;
		source.layer = 0;
		source.x = 0;
		source.y = 0;
		source.z = 0;
		
		SDL_GPUTextureLocation destination{};
		destination.texture = newTexture;
		destination.mip_level = 0;
		destination.layer = 0;
		destination.x = 0;
		destination.y = 0;
		destination.z = 0;

		SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass(commandBuffer);
		SDL_CopyGPUTextureToTexture(copyPass, &source, &destination, SDL_min(w, oldTexture->width), SDL_min(h, oldTexture->height), 1, false);
		SDL_EndGPUCopyPass(copyPass);

		renderTargets[target.tex.id] = new TextureInfo(newTexture, w, h);
		SDL_ReleaseGPUTexture(device, oldTexture->texture);
		delete oldTexture;
	}

	void GPURender::destroyRenderTarget(RenderTarget &target){
		TextureInfo* texture = renderTargets[target.tex.id];
		if (!texture)
			throw Exception("SDL-GPU: Failed to destroy texture: texture already destroyed");
		if(bindedGPUTexture == texture->texture){
			SDL_EndGPURenderPass(renderPass);
			bindedGPUTexture = nullptr;
		}
		
		SDL_ReleaseGPUTexture(device, texture->texture);
		delete texture;
		textures[target.tex.id] = nullptr;
	}

	void GPURender::bindRenderTarget(const RenderTarget &target){
		TextureInfo* texture = renderTargets[target.tex.id];

		if (renderPass)
			SDL_EndGPURenderPass(renderPass);
		
		SDL_GPUColorTargetInfo info;
		info.texture = texture->texture;
		info.mip_level = 0;
		info.layer_or_depth_plane = 0;
		SDL_FColor color;
		color.r = color.g = color.b = color.a = 0.0f;
		info.clear_color = color;
		info.load_op = SDL_GPU_LOADOP_LOAD;
		info.store_op = SDL_GPU_STOREOP_STORE;
		info.cycle = 0;

		SDL_BeginGPURenderPass(commandBuffer, &info, 1, nullptr);
		bindedGPUTexture = texture->texture;
	}

	void GPURender::bindScreenTarget(){
		if (renderPass)
			SDL_EndGPURenderPass(renderPass);
		
		SDL_GPUTexture* swapchainTexture;
		Uint32 width, height;

		if (!SDL_WaitAndAcquireGPUSwapchainTexture(commandBuffer, window, &swapchainTexture, &width, &height))
			throw Exception("SDL-GPU: Unable to get screen's swapchain texture, rendering is impossible: ", SDL_GetError());
		
		SDL_GPUColorTargetInfo info;
		info.texture = swapchainTexture;
		info.mip_level = 0;
		info.layer_or_depth_plane = 0;

		SDL_FColor color;
		color.r = color.g = color.b = 0.0f;
		color.a = 1.0f;
		info.clear_color = color;

		info.load_op = SDL_GPU_LOADOP_CLEAR;
		info.store_op = SDL_GPU_STOREOP_STORE;
		info.cycle = 0;

		SDL_BeginGPURenderPass(commandBuffer, &info, 1, nullptr);
		bindedGPUTexture = swapchainTexture;
	}

	void GPURender::clear(){
		if (renderPass)
			SDL_EndGPURenderPass(renderPass);
		
		SDL_GPUColorTargetInfo info;
		info.texture = bindedGPUTexture;
		info.mip_level = 0;
		info.layer_or_depth_plane = 0;
		
		Vec4 color = stackClearColor.top();
		SDL_FColor sdlColor;
		sdlColor.r = color.x;
		sdlColor.g = color.y;
		sdlColor.b = color.z;
		sdlColor.a = color.w;

		info.clear_color = sdlColor;
		info.load_op = SDL_GPU_LOADOP_CLEAR;
		info.store_op = SDL_GPU_STOREOP_STORE;
		info.cycle = 0;

		SDL_BeginGPURenderPass(commandBuffer, &info, 1, nullptr);
	}

	void GPURender::readPixels(const RenderTarget &target, int w, int h, void *out){
		if (w <= 0 || h <= 0)
			throw Exception("SDL-GPU: Incorrect read-pixels region size: ", w, "x", h);

		TextureInfo* texture = renderTargets[target.tex.id];

		if(renderPass)
			SDL_EndGPURenderPass(renderPass);

		bool frameBegined = commandBuffer != nullptr;
		if (!frameBegined)
			beginFrame();

		const Uint32 dataSize = w * h * 4;
		SDL_GPUTransferBufferCreateInfo transferInfo{};
		transferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
		transferInfo.size = dataSize;

		SDL_GPUTransferBuffer *transferBuffer = SDL_CreateGPUTransferBuffer(device, &transferInfo);

		if (!transferBuffer)
			throw Exception("SDL-GPU: Failed to read pixels: ", SDL_GetError());

		SDL_GPUTextureRegion source{};
		source.texture = texture->texture;
		source.mip_level = 0;
		source.layer = 0;
		source.x = 0;
		source.y = 0;
		source.z = 0;
		source.w = w;
		source.h = h;
		source.d = 1;

		SDL_GPUTextureTransferInfo destination{};
		destination.transfer_buffer = transferBuffer;
		destination.offset = 0;
		destination.pixels_per_row = 0;
		destination.rows_per_layer = 0;

		SDL_GPUCopyPass *copyPass = SDL_BeginGPUCopyPass(commandBuffer);
		SDL_DownloadFromGPUTexture(copyPass, &source, &destination);
		SDL_EndGPUCopyPass(copyPass);

		SDL_GPUFence *fence = SDL_SubmitGPUCommandBufferAndAcquireFence(commandBuffer);
		commandBuffer = nullptr;

		if (!fence) {
			SDL_ReleaseGPUTransferBuffer(device, transferBuffer);
			throw Exception("SDL-GPU: Failed to read pixels: ", SDL_GetError());
		}

		SDL_WaitForGPUFences(device, true, &fence, 1);
		SDL_ReleaseGPUFence(device, fence);

		void *mapped = SDL_MapGPUTransferBuffer(device, transferBuffer, false);
		if (!mapped) {
			SDL_ReleaseGPUTransferBuffer(device, transferBuffer);
			throw Exception("SDL-GPU: Failed to read pixels: ", SDL_GetError());
		}
		SDL_memcpy(out, mapped, dataSize);
		SDL_UnmapGPUTransferBuffer(device, transferBuffer);

		if(frameBegined)
			beginFrame();
	}

	#pragma endregion

	#pragma region Geometry Dash

	GeometryHandle GPURender::createGeometry(VertexLayout layout){
		Geometry* geometry = new Geometry;
		geometry->layout = layout;
		geometry->vertexBuffer = nullptr;
		geometry->indexBuffer = nullptr;

		geometry->vertexCount = 0;
		geometry->indexCount = 0;

		if (!geometry->vertexBuffer || !geometry->indexBuffer)
			throw Exception("SDL-GPU: Failed to create geometry: ", SDL_GetError());

		auto freeGeometry = std::ranges::find(geometries, nullptr);
		size_t index = std::distance(geometries.begin(), freeGeometry);

		if (freeGeometry != geometries.end())
			geometries[index] = geometry;
		else
			geometries.push_back(geometry);
		
		return GeometryHandle(index);
	}

	void GPURender::destroyGeometry(GeometryHandle geom){
		Geometry* geometry = geometries[geom.id];
		if(!geometry)
			throw Exception("SDL-GPU: Failed to destroy geomtry: geometry already destroyed");
	}

	void GPURender::allocGeometry(GeometryHandle geom, size_t bytes, GeometryUsage usage){
		Geometry* geometry = geometries[geom.id];

		SDL_GPUBufferCreateInfo vertexInfo{};
		vertexInfo.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
		vertexInfo.size = 0;
		geometry->vertexBuffer = SDL_CreateGPUBuffer(device, &vertexInfo);

		SDL_GPUBufferCreateInfo indexInfo{};
		vertexInfo.usage = SDL_GPU_BUFFERUSAGE_INDEX;
		vertexInfo.size = 0;
		geometry->indexBuffer = SDL_CreateGPUBuffer(device, &indexInfo);
	}

	#pragma endregion

	void GPURender::swapWindow(SDL_Window *){
		renderStatsBeginSwap();
		//flush();
		renderStatsEndSwap();
	}

	void GPURender::suspendContext(SDL_Window *){}
	void GPURender::resumeContext(SDL_Window *){}

	void GPURender::setVsync(bool value){
		vSyncMode = SDL_GPU_PRESENTMODE_VSYNC;
		if(value){
			if(SDL_WindowSupportsGPUPresentMode(device, window, SDL_GPU_PRESENTMODE_MAILBOX))
				vSyncMode = SDL_GPU_PRESENTMODE_MAILBOX;
			else if(SDL_WindowSupportsGPUPresentMode(device, window, SDL_GPU_PRESENTMODE_VSYNC))
				vSyncMode = SDL_GPU_PRESENTMODE_VSYNC;
		}
		else
			if(SDL_WindowSupportsGPUPresentMode(device, window, SDL_GPU_PRESENTMODE_IMMEDIATE))
				vSyncMode = SDL_GPU_PRESENTMODE_IMMEDIATE;
		
		SDL_SetGPUSwapchainParameters(device, window, compositionMode, vSyncMode);
	}

	void GPURender::setHDR(bool value){
		compositionMode = SDL_GPU_SWAPCHAINCOMPOSITION_SDR;
		if(value){
			if(SDL_WindowSupportsGPUSwapchainComposition(device, window, SDL_GPU_SWAPCHAINCOMPOSITION_HDR_EXTENDED_LINEAR))
				compositionMode = SDL_GPU_SWAPCHAINCOMPOSITION_HDR_EXTENDED_LINEAR;
			else if(SDL_WindowSupportsGPUSwapchainComposition(device, window, SDL_GPU_SWAPCHAINCOMPOSITION_HDR10_ST2084))
				compositionMode = SDL_GPU_SWAPCHAINCOMPOSITION_HDR10_ST2084;
		}
		else
			compositionMode = SDL_GPU_SWAPCHAINCOMPOSITION_SDR;
		
		SDL_SetGPUSwapchainParameters(device, window, compositionMode, vSyncMode);
	}

	void GPURender::bindShader(GPUShader* shader){
		bindedShader = shader;
	}

	static SDL_GPUDevice* createdDevice = 0;
	class GPURenderContext : public IRenderContext{
	public:
		GPURenderContext(SDL_Window *window) : window(window){
			if (!createdDevice)
				createdDevice = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, 0);
			if (!createdDevice)
				throw Exception("SDL-GPU: Failed to create GPU device: ", SDL_GetError());

			if (!SDL_ClaimWindowForGPUDevice(createdDevice, window)){
				SDL_DestroyGPUDevice(createdDevice);
				throw Exception("SDL-GPU: Failed to claim window for GPU device: ", SDL_GetError());
			}

			SDL_GPUPresentMode mode = SDL_GPU_PRESENTMODE_VSYNC;
			if(SDL_WindowSupportsGPUPresentMode(createdDevice, window, SDL_GPU_PRESENTMODE_IMMEDIATE))
				mode = SDL_GPU_PRESENTMODE_IMMEDIATE;

			SDL_SetGPUSwapchainParameters(createdDevice, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, mode);

			Log("SDL-GPU API driver: ", SDL_GetGPUDeviceDriver(createdDevice));
		}

		~GPURenderContext(){
			SDL_ReleaseWindowFromGPUDevice(createdDevice, window);
			SDL_DestroyGPUDevice(createdDevice);
		}
	private:
		SDL_Window* window;
	};

	bool gpuProbe(SDL_Window *window){
	#ifdef SUNSHINE_GPU_SHADERS
		if (!SDL_GPUSupportsShaderFormats(SDL_GPU_SHADERFORMAT_SPIRV, 0))
			return false;

		SDL_GPUDevice *probe = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, 0);
		if (!probe)
			return false;

		if (!SDL_ClaimWindowForGPUDevice(probe, window)){
			SDL_DestroyGPUDevice(probe);
			return false;
		}

		SDL_ReleaseWindowFromGPUDevice(probe, window);
		if (probedDevice)
			SDL_DestroyGPUDevice(probedDevice);

		probedDevice = probe;
		return true;
	#else
		(void) window;
		return false;
	#endif
	}

	IRenderContext *createGPURenderContext(SDL_Window *window){
		return new GPURenderContext(window);
	}

	IRender *createGPURender(const Config &conf){
		return new GPURender();
	}
}
//#endif
