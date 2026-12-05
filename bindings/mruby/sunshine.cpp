#include <SDL3/SDL_platform_defines.h>
#include <SDL3/SDL_revision.h>
#include <mruby.h>
#include "config.h"
#include "sunshine.h"
#include "sharedstate.h"
#include "meow.h"

void SunshineBindingInit(mrb_state *mrb){
    struct RClass *m = mrb_define_module(mrb, "Sunshine");
    mrb_define_const(mrb, m, "SDL", mrb_str_new_lit(mrb, SDL_REVISION));
	mrb_define_const(mrb, m, "VERSION", mrb_str_new_lit(mrb, VERSION_STRING));
	mrb_define_const(mrb, m, "RENDERER", mrb_str_new_cstr(mrb, conf.renderer.c_str()));
	mrb_define_const(mrb, m, "RENDER_API", mrb_str_new_cstr(mrb, shState->render().apiName()));

	//detect unsupported platform
	#ifdef defined(SDL_PLATFORM_VITA) || defined(SDL_PLATFORM_HAIKU) || \
			defined(SDL_PLATFORM_EMSCRIPTEN) || defined(SDL_PLATFORM_UNIX) || \
			defined(SDL_PLATFORM_ANDROID) || defined(TERMUX)
		mrb_define_const(mrb, m, "UNSUPPORTED_ENVIROMENT", mrb_true_value());
	#else
		mrb_define_const(mrb, m, "UNSUPPORTED_ENVIROMENT", mrb_false_value());
	#endif
}
