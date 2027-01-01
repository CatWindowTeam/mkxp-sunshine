#include <SDL3/SDL_platform_defines.h>
#include <SDL3/SDL_revision.h>
#include <SDL3/SDL_timer.h>
#include <mruby.h>
#include "meow.h"
#include "input.h"
#include "config.h"
#include "graphics.h"
#include "sharedstate.h"

namespace SunshineMruby{
	// use one ruby call instead multiple for update
	static mrb_value SunshineUpdate(mrb_state *mrb, mrb_value self){
		shState->graphics().update();
		shState->input().update();
		#ifdef SDL_PLATFORM_DOS
			//https://wiki.libsdl.org/SDL3/README-dos
			SDL_Delay(0);
		#endif
		return mrb_nil_value();
	}
}

void SunshineBindingInit(mrb_state *mrb){
    struct RClass *m = mrb_define_module(mrb, "Sunshine");
    mrb_define_const(mrb, m, "SDL", mrb_str_new_lit(mrb, SDL_REVISION));
	mrb_define_const(mrb, m, "VERSION", mrb_str_new_lit(mrb, VERSION_STRING));
	mrb_define_const(mrb, m, "RENDERER", mrb_str_new_cstr(mrb, conf.renderer.c_str()));
	mrb_define_const(mrb, m, "RENDER_API", mrb_str_new_cstr(mrb, shState->render().apiName()));

	mrb_define_module_function(mrb, m, "update", SunshineMruby::SunshineUpdate, MRB_ARGS_NONE());
	
	//detect unsupported platform
	#ifdef defined(SDL_PLATFORM_VITA) || defined(SDL_PLATFORM_HAIKU) || \
			defined(SDL_PLATFORM_EMSCRIPTEN) || defined(SDL_PLATFORM_UNIX) || \
			defined(SDL_PLATFORM_ANDROID) || defined(TERMUX) || defined(SDL_PLATFORM_DOS)
		mrb_define_const(mrb, m, "UNSUPPORTED_ENVIROMENT", mrb_true_value());
	#else
		mrb_define_const(mrb, m, "UNSUPPORTED_ENVIROMENT", mrb_false_value());
	#endif
}
