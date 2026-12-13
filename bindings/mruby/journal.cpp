#include <mruby.h>
#ifdef SUNSHINE_JOURNAL_DISABLE
	#include "journal/dummy.h"
#else
	#include "journal/network.h"
#endif
#include <mruby.h>

void journalBindingInit(mrb_state *mrb){
	JournalInit();
	struct RClass *m = mrb_define_module(mrb, "Journal");
	mrb_define_module_function(mrb, m, "set", journalSet, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, m, "setLang", journalLangSet, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, m, "active?", journalActive, MRB_ARGS_NONE());
}
