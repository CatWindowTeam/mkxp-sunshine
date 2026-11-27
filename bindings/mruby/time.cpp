#include <mruby.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_time.h>
#include "logger.h"

static SDL_DateTime dt;
static SDL_Time ticks;

static mrb_value get_month(mrb_state *mrb, mrb_value self){
	return mrb_fixnum_value(dt.month);
}

static mrb_value get_day(mrb_state *mrb, mrb_value self){
	return mrb_fixnum_value(dt.day);
}

static mrb_value get_hours(mrb_state *mrb, mrb_value self){
	return mrb_fixnum_value(dt.hour);
}

void TimeBindingInit(mrb_state *mrb){
	struct RClass *m = mrb_define_module(mrb, "CTime");
	mrb_define_module_function(mrb, m, "month", get_month, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, m, "day", get_day, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, m, "hour", get_hours, MRB_ARGS_NONE());
	if (!SDL_GetCurrentTime(&ticks)){
		Log("SDL_GetCurrentTime failed: ", SDL_GetError());
		return;
	}

	if (!SDL_TimeToDateTime(ticks, &dt, true)){
		Log("SDL_TimeToDateTime failed: ", SDL_GetError());
		return;
	}
}
