#pragma once
#include <string>
#include <SDL3/SDL_stdinc.h>
#include "render/irender.h"

namespace Render{
	#ifdef RENDER_GL_MKXP
		bool glProbe(SDL_Window *window);
		void glSetupWindowAttributes();
		IRenderContext *createGLRenderContext(SDL_Window *window);
		IRender *createGLRender();
	#endif

	#ifdef RENDER_SIMPLE
		bool sdlProbe(SDL_Window *window);
		IRenderContext *createSDLRenderContext(SDL_Window *window);
		IRender *createSDLRender(const Config &conf);
	#endif

	#ifdef RENDER_GPU
		bool gpuProbe(SDL_Window *window);
		IRenderContext *createGPURenderContext(SDL_Window *window);
		IRender *createGPURender(const Config &conf);
	#endif
}