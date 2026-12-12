#include <mruby.h>
#include "logger.h"

static const char *valueToString(mrb_state *mrb, mrb_value v){
	mrb_value str = mrb_obj_as_string(mrb, v);
	return RSTRING_CSTR(mrb, str);
}

static mrb_value loggerDebug(mrb_state *mrb, mrb_value self){
	#ifndef NDEBUG
		mrb_value v;
		mrb_get_args(mrb, "o", &v);
		Debug_Log(valueToString(mrb, v));
		return v;
	#else
		return mrb_nil_value();
	#endif
}

static mrb_value loggerInfo(mrb_state *mrb, mrb_value self){
	mrb_value v;
	mrb_get_args(mrb, "o", &v);
	Log(valueToString(mrb, v));
	return v;
}

static mrb_value loggerWarn(mrb_state *mrb, mrb_value self){
	mrb_value v;
	mrb_get_args(mrb, "o", &v);
	Warn_Log(valueToString(mrb, v));
	return v;
}

static mrb_value loggerError(mrb_state *mrb, mrb_value self){
	mrb_value v;
	mrb_get_args(mrb, "o", &v);
	Error_Log(valueToString(mrb, v));
	return v;
}

void LoggerInit(mrb_state *mrb){
	struct RClass *module = mrb_define_module(mrb, "Logger");
	mrb_define_module_function(mrb, module, "error", loggerError, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "warn", loggerWarn, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "info", loggerInfo, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "debug", loggerDebug, MRB_ARGS_REQ(1));
}
