#include <mruby.h>
#include <SDL3/SDL_platform_defines.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_timer.h>
#include "sharedstate.h"
#include "eventthread.h"
#include "logger.h"
#include "meow.h"
#include "niko1.png.xxd"
#include "niko2.png.xxd"
#include "niko3.png.xxd"

static constexpr int NIKO_COUNT = 3;
static bool movement_complete = false;
static SDL_Texture* niko[NIKO_COUNT]{};
static int niko_index = 0;
static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Rect d{};
static int x, y, window_x, window_y, w_height;

void nikoStart_create_window(void *userdata){
	window = SDL_CreateWindow("kitty", 48, 64, SDL_WINDOW_ALWAYS_ON_TOP | SDL_WINDOW_BORDERLESS | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_TRANSPARENT | SDL_WINDOW_NOT_FOCUSABLE);
	NULL_CHECK(window);
	renderer = SDL_CreateRenderer(window, NULL);
	NULL_CHECK(renderer);

	niko[0] = SDL_CreateTextureFromSurface(renderer, IMG_LoadPNG_IO(SDL_IOFromMem(assets_niko1_png, assets_niko1_png_len)));
	niko[1] = SDL_CreateTextureFromSurface(renderer, IMG_LoadPNG_IO(SDL_IOFromMem(assets_niko2_png, assets_niko2_png_len)));
	niko[2] = SDL_CreateTextureFromSurface(renderer, IMG_LoadPNG_IO(SDL_IOFromMem(assets_niko3_png, assets_niko3_png_len)));

	if(!SDL_GetDisplayBounds(SDL_GetPrimaryDisplay(), &d)){
		SDL_DestroyRenderer(renderer);
	    SDL_DestroyWindow(window);
	    return;
	}
	
	if(SDL_GetWindowPosition(shState->rtData().window, &x, &y)) {
		SDL_GetWindowSize(shState->rtData().window, NULL, &w_height);
	    SDL_SetWindowPosition(window, x, y + (w_height / 2));
	}else{
		Log("Failed :(");
		SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
	}
}

void nikoStart_destroy_window(void *userdata){
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
}

void nikoStart_callback(void *userdata){
	niko_index = (niko_index + 1) % NIKO_COUNT;
	SDL_RenderClear(renderer);
	SDL_GetWindowPosition(window, &window_x, &window_y);
	if(window_y >= d.y + d.h) {
		movement_complete = true;
		return;
	}

	SDL_RenderTexture(renderer, niko[niko_index], NULL, NULL);
	SDL_RenderPresent(renderer);
	
	SDL_SetWindowPosition(window, window_x, window_y + 1);
	SDL_SyncWindow(window);
}

static mrb_value nikoStart_dummy(mrb_state *mrb, mrb_value self){
	return mrb_nil_value();
}

// default
static mrb_value nikoStart(mrb_state *mrb, mrb_value self){
	if(!SDL_RunOnMainThread(nikoStart_create_window, NULL, true)){
		Error_Log("SDL_RunOnMainThread Failed! ", SDL_GetError());
	}

	while(!movement_complete){
		if(!SDL_RunOnMainThread(nikoStart_callback, NULL, true)){
			Error_Log("SDL_RunOnMainThread Failed! ", SDL_GetError());
		}
		SDL_Delay(512);
	}

	if(!SDL_RunOnMainThread(nikoStart_destroy_window, NULL, true)){
		Error_Log("SDL_RunOnMainThread Failed! ", SDL_GetError());
	}
	
	return mrb_nil_value();
}

void nikoBindingInit(mrb_state *mrb){
	struct RClass *m = mrb_define_module(mrb, "Niko");
	#ifdef SDL_PLATFORM_ANDROID
		mrb_define_module_function(mrb, m, "do_your_thing", nikoStart_dummy, MRB_ARGS_NONE());
	#else
		if(SDL_strcmp(SDL_GetCurrentVideoDriver(), "wayland") == 0){
			//TODO: wayland implementation
			mrb_define_module_function(mrb, m, "do_your_thing", nikoStart_dummy, MRB_ARGS_NONE());
		}else{
			mrb_define_module_function(mrb, m, "do_your_thing", nikoStart, MRB_ARGS_NONE());
		}
	#endif
}
