#include "config.h"
#include "exception.h"
#include "render/irender.h"
#include "render/backends.h"
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_video.h>
#include <string>

namespace Render{
	static IRender *activeInstance = 0;

	IRender &activeRender(){
		return *activeInstance;
	}

	void setActiveRender(IRender *render){
		activeInstance = render;
	}

	Uint64 renderWindowFlags(std::string &backend_name){
		if(backend_name == "gl-mkxp"){
			return SDL_WINDOW_OPENGL;
		}else{
			return 0;
		}
	}

	void setupRenderWindowAttributes(std::string &backend_name){
		if(backend_name == "gl-mkxp"){
			#ifdef RENDER_GL_MKXP
				glSetupWindowAttributes();
			#endif
		}
	}

	IRenderContext *createRenderContext(SDL_Window *window, std::string &backend_name){
		if(backend_name == "gpu"){
			#ifdef RENDER_GPU
				return createGPURenderContext(window);
			#else
				throw Exception("GPU render backend disabled");
			#endif
		}else if(backend_name == "gl-mkxp"){
			#ifdef RENDER_GL_MKXP
				return createGLRenderContext(window);
			#else
				throw Exception("GL-mkxp render backend disabled");
			#endif
		}else{
			#ifdef RENDER_SIMPLE
				return createSDLRenderContext(window);
			#else
				throw Exception("Simple render backend disabled");
			#endif
		}
	}

	bool probeRenderBackend(SDL_Window *window, std::string &backend_name){
		if(backend_name == "gpu")
			#ifdef RENDER_GPU
				return gpuProbe(window);
			#else
				throw Exception("GPU render backend disabled");
			#endif
		
		else if(backend_name == "gl-mkxp")
			#ifdef RENDER_GL_MKXP
				return glProbe(window);
			#else
				throw Exception("GL-mkxp render backend disabled");
			#endif

		else
			#ifdef RENDER_SIMPLE
				return sdlProbe(window);
			#else
				throw Exception("Simple render backend disabled");
			#endif
	}

	IRender *createRender(std::string &backend_name){
		if(backend_name == "gpu")
			#ifdef RENDER_GPU
				return createGPURender(conf);
			#else
				throw Exception("GPU render backend disabled");
			#endif

		else if(backend_name == "gl-mkxp")
			#ifdef RENDER_GL_MKXP
				return createGLRender();
			#else
				throw Exception("GL-mkxp render backend disabled");
			#endif

		else
			#ifdef RENDER_SIMPLE
				return createSDLRender(conf);
			#else
				throw Exception("Simple render backend disabled");
			#endif
	}
}