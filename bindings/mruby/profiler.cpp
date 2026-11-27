#include <mruby.h>
#include <SDL3/SDL_timer.h>
#include <string>
#include <vector>
#include "logger.h"

struct ProfilerFrame{
	ptrdiff_t depth;
	const mrb_irep *irep;
	Uint64 start;
	std::string description;
};

static std::vector<ProfilerFrame> frames;

static void finishFrame(){
	Log("[PROFILER] ", frames.back().description, " dur_ns=", SDL_GetTicksNS() - frames.back().start);
	frames.pop_back();
}

static std::string describeFrame(mrb_state *mrb, const mrb_irep *irep, const mrb_code *pc){
	const mrb_callinfo *ci = mrb->c->ci;
	const char *method = mrb_sym_name(mrb, ci->mid);
	uint32_t offset = static_cast<uint32_t>(pc - irep->iseq);
	const char *path = mrb_debug_get_filename(mrb, irep, offset);
	int32_t line = mrb_debug_get_line(mrb, irep, offset);
	const char *className = mrb_class_name(mrb, ci->u.target_class);

	return std::string(method ? method : "?") + " " + (path ? path : "?") + ":" + std::to_string(line) +
		" class=" + (className ? className : "?");
}

static void profilerHook(mrb_state *mrb, const mrb_irep *irep, const mrb_code *pc, mrb_value *regs){
	ptrdiff_t depth = mrb->c->ci - mrb->c->cibase;
	while (!frames.empty() && (frames.back().depth > depth || (frames.back().depth == depth && frames.back().irep != irep)))
		finishFrame();

	const mrb_callinfo *ci = mrb->c->ci;
	if (pc != irep->iseq || !ci->mid || !ci->proc || !MRB_PROC_SCOPE_P(ci->proc))
		return;

	if (!mrb_debug_get_filename(mrb, irep, 0))
		return;

	if (!frames.empty() && frames.back().depth == depth)
		finishFrame();

	frames.push_back({ depth, irep, SDL_GetTicksNS(), describeFrame(mrb, irep, pc) });
}

static mrb_value profilerSet(mrb_state *mrb, mrb_value self){
	mrb_bool enabled;
	mrb_get_args(mrb, "b", &enabled);
	frames.clear();
	mrb->code_fetch_hook = enabled ? profilerHook : nullptr;
	return mrb_nil_value();
}

void ProfilerBindingInit(mrb_state *mrb){
	struct RClass *module = mrb_define_module(mrb, "Profiler");
	mrb_define_module_function(mrb, module, "set", profilerSet, MRB_ARGS_REQ(1));
}
