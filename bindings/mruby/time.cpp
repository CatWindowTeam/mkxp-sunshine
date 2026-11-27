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

static mrb_value ctimeAt(mrb_state *mrb, mrb_value self){
	mrb_value *argv;
	mrb_int argc;
	mrb_get_args(mrb, "*", &argv, &argc);
	if (argc < 1 || argc > 2)
		mrb_argnum_error(mrb, argc, 1, 2);

	if (!mrb_class_defined(mrb, "Time"))
		mrb_raise(mrb, E_NOTIMP_ERROR, "CTime.at requires the mruby-time gem");

	return mrb_funcall_argv(mrb, mrb_obj_value(mrb_class_get(mrb, "Time")), mrb_intern_lit(mrb, "at"), argc, argv);
}

void TimeBindingInit(mrb_state *mrb){
	struct RClass *m = mrb_define_module(mrb, "CTime");
	mrb_define_module_function(mrb, m, "month", get_month, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, m, "day", get_day, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, m, "hour", get_hours, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, m, "at", ctimeAt, MRB_ARGS_ARG(1, 1));
	if (!SDL_GetCurrentTime(&ticks)){
		Log("SDL_GetCurrentTime failed: ", SDL_GetError());
		return;
	}

	if (!SDL_TimeToDateTime(ticks, &dt, true)){
		Log("SDL_TimeToDateTime failed: ", SDL_GetError());
		return;
	}
}
