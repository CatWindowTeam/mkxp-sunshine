//TODO: implementation that work in main thread(and don't do SEGFAULT)

#include <mruby.h>
#include <SDL3/SDL_platform_defines.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_surface.h>
#include <SDL3/SDL_timer.h>
#include "sharedstate.h"
#include "eventthread.h"
#include "logger.h"
#include "meow.h"
#include "exception.h"
#include "niko1.png.xxd"
#include "niko2.png.xxd"
#include "niko3.png.xxd"

static constexpr int NIKO_COUNT = 3;
static bool movement_complete = false;
static SDL_Surface* niko[NIKO_COUNT]{};
static int niko_index = 0;
static SDL_Window *window;
static SDL_Surface* windowSurface;
static SDL_Rect d{};
static int x, y, window_x, window_y, w_height;

static mrb_value nikoStart_dummy(mrb_state *mrb, mrb_value self){
	return mrb_nil_value();
}

// default
static mrb_value nikoStart(mrb_state *mrb, mrb_value self){
	window = SDL_CreateWindow("kitty", 48, 64, SDL_WINDOW_ALWAYS_ON_TOP | SDL_WINDOW_BORDERLESS | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_TRANSPARENT);
	NULL_CHECK(window);
	windowSurface = SDL_GetWindowSurface(window);
	NULL_CHECK(windowSurface);
	
	niko[0] = IMG_LoadPNG_IO(SDL_IOFromMem(assets_niko1_png, assets_niko1_png_len));
	niko[1] = IMG_LoadPNG_IO(SDL_IOFromMem(assets_niko2_png, assets_niko2_png_len));
	niko[2] = IMG_LoadPNG_IO(SDL_IOFromMem(assets_niko3_png, assets_niko3_png_len));

	if(!SDL_GetDisplayBounds(SDL_GetPrimaryDisplay(), &d)){
	    SDL_DestroyWindow(window);
	    return mrb_nil_value();
	}
	
	if(SDL_GetWindowPosition(shState->rtData().window, &x, &y)) {
		SDL_GetWindowSize(shState->rtData().window, NULL, &w_height);
	    SDL_SetWindowPosition(window, x, y + (w_height / 2));
	}else{
		SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
	}

	while(!movement_complete){
		niko_index = (niko_index + 1) % NIKO_COUNT;
		SDL_GetWindowPosition(window, &window_x, &window_y);
		if(window_y >= d.y + d.h) {
			movement_complete = true;
			return mrb_nil_value();
		}

		SDL_BlitSurface(niko[niko_index], nullptr, windowSurface, nullptr);	
		SDL_SetWindowPosition(window, window_x, window_y + 1);
		SDL_UpdateWindowSurface(window);
		SDL_SyncWindow(window);
		SDL_Delay(256);
	}

	SDL_DestroyWindow(window);
	movement_complete = false;
	return mrb_nil_value();
}

void nikoBindingInit(mrb_state *mrb){
	struct RClass *m = mrb_define_module(mrb, "Niko");
	#if defined(SDL_PLATFORM_ANDROID) || defined(SDL_PLATFORM_DOS)
		mrb_define_module_function(mrb, m, "do_your_thing", nikoStart_dummy, MRB_ARGS_NONE());
	#else
		//if(SDL_strcmp(SDL_GetCurrentVideoDriver(), "wayland") == 0){
		//	mrb_define_module_function(mrb, m, "do_your_thing", nikoStart_dummy, MRB_ARGS_NONE());
		//}else{
		//	mrb_define_module_function(mrb, m, "do_your_thing", nikoStart, MRB_ARGS_NONE());
		//}
		mrb_define_module_function(mrb, m, "do_your_thing", nikoStart_dummy, MRB_ARGS_NONE());
	#endif
}
