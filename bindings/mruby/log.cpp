#include <mruby.h>
#include "meow.h"
#include "logger.h"

static const char *valueToString(mrb_state *mrb, mrb_value v){
	mrb_value str = mrb_obj_as_string(mrb, v);
	return RSTRING_CSTR(mrb, str);
}

static mrb_value loggerSetLogLevel(mrb_state *mrb, mrb_value self){
	mrb_int level;
	mrb_get_args(mrb, "i", &level);
	loglevel = level;
	return mrb_fixnum_value(level);
}

static mrb_value loggerDebug(mrb_state *mrb, mrb_value self){
	mrb_value v;
	mrb_get_args(mrb, "o", &v);
	if (loglevel >= 4)
		Log("[DEBUG] ", valueToString(mrb, v));
	return v;
}

static mrb_value loggerInfo(mrb_state *mrb, mrb_value self){
	mrb_value v;
	mrb_get_args(mrb, "o", &v);
	if (loglevel >= 3)
		Log("[INFO] ", valueToString(mrb, v));
	return v;
}

static mrb_value loggerWarn(mrb_state *mrb, mrb_value self){
	mrb_value v;
	mrb_get_args(mrb, "o", &v);
	if (loglevel >= 2)
		Log("[WARN] ", valueToString(mrb, v));
	return v;
}

static mrb_value loggerError(mrb_state *mrb, mrb_value self){
	mrb_value v;
	mrb_get_args(mrb, "o", &v);
	if (loglevel >= 1)
		Log("[ERROR] ", valueToString(mrb, v));
	return v;
}

void LoggerInit(mrb_state *mrb){
	struct RClass *module = mrb_define_module(mrb, "Logger");
	mrb_define_module_function(mrb, module, "error", loggerError, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "warn", loggerWarn, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "info", loggerInfo, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "debug", loggerDebug, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "log_level=", loggerSetLogLevel, MRB_ARGS_REQ(1));
}
