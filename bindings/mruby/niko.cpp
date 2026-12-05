#include <mruby.h>
#include <SDL3/SDL_platform_defines.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_timer.h>
#include "sharedstate.h"
#include "logger.h"
#include "meow.h"
#include "niko1.png.xxd"
#include "niko2.png.xxd"
#include "niko3.png.xxd"

static constexpr int NIKO_COUNT = 3;
static bool wait_complete = true;
static SDL_Texture* niko[NIKO_COUNT]{};
static int niko_index = 0;

void nikoStart_callback(void *userdata){
	SDL_Window *window = SDL_CreateWindow("kitty", 48, 64, SDL_WINDOW_BORDERLESS | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_TRANSPARENT | SDL_WINDOW_NOT_FOCUSABLE);
	NULL_CHECK(window);

	SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
	
	SDL_Renderer *renderer = SDL_CreateRenderer(window, NULL);
	NULL_CHECK(window);
	
	niko[0] = SDL_CreateTextureFromSurface(renderer, IMG_LoadPNG_IO(SDL_IOFromMem(assets_niko1_png, assets_niko1_png_len)));
	niko[1] = SDL_CreateTextureFromSurface(renderer, IMG_LoadPNG_IO(SDL_IOFromMem(assets_niko2_png, assets_niko2_png_len)));
	niko[2] = SDL_CreateTextureFromSurface(renderer, IMG_LoadPNG_IO(SDL_IOFromMem(assets_niko3_png, assets_niko3_png_len)));
	
	
	SDL_Rect d{};
	if(!SDL_GetDisplayBounds(SDL_GetPrimaryDisplay(), &d)){
		Log("bruh");
		SDL_DestroyRenderer(renderer);
	    SDL_DestroyWindow(window);
	    return;
	}

	int window_y;
	while (true){
		niko_index = (niko_index + 1) % NIKO_COUNT;
		
		SDL_RenderClear(renderer);
	    SDL_GetWindowPosition(window, NULL, &window_y);
	    if(window_y >= d.y + d.h) {
	        break;
	    }

		SDL_RenderTexture(renderer, niko[niko_index], NULL, NULL);
		SDL_RenderPresent(renderer);
		
	    SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, window_y + 1);
	    SDL_SyncWindow(window);
	    SDL_Delay(512);
	}

	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
}

void nikoStartwayland_callback(void *userdata){
	Log("nikoStart_callback wayland ", SDL_IsMainThread());
}

//for platforms like android
static mrb_value nikoStart_dummy(mrb_state *mrb, mrb_value self){
	return mrb_nil_value();
}

// default
static mrb_value nikoStart(mrb_state *mrb, mrb_value self){
	if(!SDL_RunOnMainThread(nikoStart_callback, NULL, wait_complete)){
		Error_Log("SDL_RunOnMainThread Failed! ", SDL_GetError());
	}
	
	while(wait_complete){}
	return mrb_nil_value();
}

// TODO: wayland impelemntation
static mrb_value nikoStart_wayland(mrb_state *mrb, mrb_value self){
	if(!SDL_RunOnMainThread(nikoStartwayland_callback, NULL, wait_complete)){
		Error_Log("SDL_RunOnMainThread Failed! ", SDL_GetError());
	}
	
	while(wait_complete){}
	return mrb_nil_value();
}

void nikoBindingInit(mrb_state *mrb){
	struct RClass *m = mrb_define_module(mrb, "Niko");
	#ifdef SDL_PLATFORM_ANDROID
		mrb_define_module_function(mrb, m, "do_your_thing", nikoStart_dummy, MRB_ARGS_NONE());
	#else
		if(SDL_strcmp(SDL_GetCurrentVideoDriver(), "wayland") == 0){
			mrb_define_module_function(mrb, m, "do_your_thing", nikoStart_wayland, MRB_ARGS_NONE());
		}else{
			mrb_define_module_function(mrb, m, "do_your_thing", nikoStart, MRB_ARGS_NONE());
		}
	#endif
}
