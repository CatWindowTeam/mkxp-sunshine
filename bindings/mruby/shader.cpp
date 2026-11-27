#include <mruby.h>
#include "render/effects.h"

void shaderBindingInit(mrb_state *mrb){
	struct RClass *module = mrb_define_module(mrb, "Shader");

	#define DEFINE_CONST(name, rb) \
		mrb_define_const(mrb, module, #rb, mrb_fixnum_value(ShaderType::SHADER_##name));
	SHADER_LIST(DEFINE_CONST)
	#undef DEFINE_CONST
}
