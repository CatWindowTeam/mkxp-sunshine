#include "data.h"
#include <mruby.h>
#include <stdexcept>

void exceptions_binding(mrb_state *mrb){
	MRBBindingData *data = static_cast<MRBBindingData*>(mrb->ud);
	if (!data)
		throw std::runtime_error("failed to acquire MRB binding data");

	struct RClass *standardError = mrb_class_get(mrb, "StandardError");
	struct RClass *exception = mrb_class_get(mrb, "Exception");

	data->shudownExc = mrb_define_class(mrb, "ShutdownError", standardError);
	data->exc[MrbExcRGSS] = mrb_define_class(mrb, "RGSSError", standardError);
	data->exc[MrbExcReset] = mrb_define_class(mrb, "Reset", exception);
	data->exc[MrbExcPHYSFS] = mrb_define_class(mrb, "PHYSFSError", exception);
	data->exc[MrbExcSDL] = mrb_define_class(mrb, "SDLError", exception);
	data->exc[MrbExcMKXP] = mrb_define_class(mrb, "MKXPError", exception);
	data->exc[MrbExcIO] = mrb_define_class(mrb, "IOError", standardError);
	data->exc[MrbExcType] = mrb_class_get(mrb, "TypeError");
	data->exc[MrbExcArgument] = mrb_class_get(mrb, "ArgumentError");

	struct RClass *errno_mod = mrb_module_get(mrb, "Errno");
	data->exc[MrbExcENOENT] = mrb_class_get_under(mrb, errno_mod, "ENOENT");
}
