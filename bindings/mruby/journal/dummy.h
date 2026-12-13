#include <mruby.h>
void JournalInit(){}

static mrb_value journalSet(mrb_state *mrb, mrb_value self){
	return mrb_nil_value();
}

static mrb_value journalLangSet(mrb_state *mrb, mrb_value self){
	return mrb_nil_value();
}

static mrb_value journalActive(mrb_state *mrb, mrb_value self){
	return mrb_nil_value();
}

void journalBindingInit(mrb_state *mrb){
	JournalInit();
	struct RClass *m = mrb_define_module(mrb, "Journal");
	mrb_define_module_function(mrb, m, "set", journalSet, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, m, "setLang", journalLangSet, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, m, "active?", journalActive, MRB_ARGS_NONE());
}
