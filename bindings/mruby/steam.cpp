#include "sharedstate.h"
#include <mruby.h>

static mrb_value steamEnabled(mrb_state *mrb, mrb_value self){
	return mrb_false_value();
}

static mrb_value steamUnlock(mrb_state *mrb, mrb_value self){
	return mrb_nil_value();
}

static mrb_value steamLock(mrb_state *mrb, mrb_value self){
	return mrb_nil_value();
}

static mrb_value steamUnlocked(mrb_state *mrb, mrb_value self){
	return mrb_false_value();
}

void steamBindingInit(mrb_state *mrb){
    struct RClass *module = mrb_define_module(mrb, "Steam");
    
	/* Functions */
	mrb_define_module_function(mrb, module, "enabled?", steamEnabled, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "unlock", steamUnlock, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "lock", steamLock, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "unlocked?", steamUnlocked, MRB_ARGS_REQ(1));
}
