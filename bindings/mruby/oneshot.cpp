#include "oneshot.h"
#include "time.h"
#include "sharedstate.h"
#include "eventthread.h"
#include "binding-utils.h"
#include <mruby.h>
#include <sys/types.h>
#include <unistd.h>
#include <zlib.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_stdinc.h>

static mrb_value oneshotSetYesNo(mrb_state *mrb, mrb_value self){
	mrb_value yesObj, noObj;
	mrb_get_args(mrb, "oo", &yesObj, &noObj);
	const char *yes = getStringArg(mrb, yesObj);
	const char *no = getStringArg(mrb, noObj);
	shState->oneshot().setYesNo(yes, no);
	return mrb_nil_value();
}

static mrb_value oneshotMsgBox(mrb_state *mrb, mrb_value self){
	mrb_int type;
	mrb_value bodyObj;
	mrb_value titleObj = mrb_nil_value();
	mrb_get_args(mrb, "io|o", &type, &bodyObj, &titleObj);
	const char *body = getStringArg(mrb, bodyObj);
	const char *title = mrb_nil_p(titleObj) ? "" : getStringArg(mrb, titleObj);
	return shState->oneshot().msgbox(type, body, title) ? mrb_true_value() : mrb_false_value();
}

static mrb_value oneshotTextInput(mrb_state *mrb, mrb_value self){
	mrb_value promptObj;
	mrb_int char_limit = 100;
	mrb_value fontObj = mrb_nil_value();
	mrb_get_args(mrb, "o|io", &promptObj, &char_limit, &fontObj);
	const char *prompt = getStringArg(mrb, promptObj);
	const char *font = mrb_nil_p(fontObj) ? "" : getStringArg(mrb, fontObj);
	return mrb_str_new_cstr(mrb, shState->oneshot().textinput(prompt, char_limit, font).c_str());
}

static mrb_value oneshotResetObscured(mrb_state *mrb, mrb_value self){
	shState->oneshot().resetObscured();
	return mrb_nil_value();
}

static mrb_value oneshotObscuredCleared(mrb_state *mrb, mrb_value self){
	return shState->oneshot().obscuredCleared() ? mrb_true_value() : mrb_false_value();
}

static mrb_value oneshotAllowExit(mrb_state *mrb, mrb_value self){
	bool allowExit;
	mrb_get_args(mrb, "b", &allowExit);
	shState->oneshot().setAllowExit(allowExit);
	return mrb_nil_value();
}

static mrb_value oneshotExiting(mrb_state *mrb, mrb_value self){
	bool exiting;
	mrb_get_args(mrb, "b", &exiting);
	shState->oneshot().setExiting(exiting);
	return mrb_nil_value();
}

static mrb_value oneshotShake(mrb_state *mrb, mrb_value self){
	int absx, absy;
	SDL_GetWindowPosition(shState->rtData().window, &absx, &absy);
	SDL_srand(time(NULL));
	for (int i = 0; i < 60; ++i) {
		int max = 60 - i;
		int x = SDL_rand(RAND_MAX) % (max * 2) - max;
		int y = SDL_rand(RAND_MAX) % (max * 2) - max;
		SDL_SetWindowPosition(shState->rtData().window, absx + x, absy + y);
		SDL_Delay(20);
	}
	return mrb_nil_value();
}

static mrb_value oneshotCRC32(mrb_state *mrb, mrb_value self){
	const char *string;
	mrb_int length;
	mrb_get_args(mrb, "s", &string, &length);
	uLong crc = crc32(0L, Z_NULL, 0);
	crc = crc32(crc, reinterpret_cast<const Bytef*>(string), length);
	return mrb_int_value(mrb, static_cast<mrb_int>(static_cast<std::uint32_t>(crc)));
}

static mrb_value oneshotSetObscuredUpdating(mrb_state *mrb, mrb_value self){
	bool value;
	mrb_get_args(mrb, "b", &value);
	shState->oneshot().setObscuredUpdating(value);
	return mrb_nil_value();
}

void oneshotBindingInit(mrb_state *mrb){
	auto module = mrb_define_module(mrb, "Oneshot");
	auto msg = mrb_define_module_under(mrb, module, "Msg");

	// Constants
	//OS
	#ifdef SDL_PLATFORM_WINDOWS
		mrb_define_const(mrb, module, "PLATFORM", mrb_str_new_cstr(mrb, "desktop"));
	#elif SDL_PLATFORM_UNIX
		mrb_define_const(mrb, module, "PLATFORM", mrb_str_new_cstr(mrb, "unix"));
	#elif SDL_PLATFORM_ANDROID
		#ifdef TERMUX
			mrb_define_const(mrb, module, "PLATFORM", mrb_str_new_cstr(mrb, "unix"));
		#else
			mrb_define_const(mrb, module, "PLATFORM", mrb_str_new_cstr(mrb, "mobile"));
		#endif
	#elif defined(SDL_PLATFORM_EMSCRIPTEN) || defined(SDL_PLATFORM_DOS) || defined(SDL_PLATFORM_VITA) || defined(SDL_PLATFORM_HAIKU)
		mrb_define_const(mrb, module, "PLATFORM", mrb_str_new_cstr(mrb, "limited"));
	#endif

	#ifdef SDL_PLATFORM_UNIX
		mrb_define_const(mrb, module, "PLATFORM", mrb_str_new_cstr(mrb, shState->oneshot().desktopEnv.c_str()));
	#endif
	mrb_define_const(mrb, module, "USER_NAME", mrb_str_new_cstr(mrb, shState->oneshot().userName().c_str()));
	mrb_define_const(mrb, module, "SAVE_PATH", mrb_str_new_cstr(mrb, shState->oneshot().savePath().c_str()));
	mrb_define_const(mrb, module, "DOCS_PATH", mrb_str_new_cstr(mrb, shState->oneshot().docsPath().c_str()));
	mrb_define_const(mrb, module, "GAME_PATH", mrb_str_new_cstr(mrb, shState->oneshot().gamePath().c_str()));
	mrb_define_const(mrb, module, "JOURNAL", mrb_str_new_cstr(mrb, shState->oneshot().journal().c_str()));
	mrb_define_const(mrb, module, "LANG", mrb_str_new_cstr(mrb, shState->oneshot().lang().c_str()));
	mrb_define_const(mrb, msg, "INFO", mrb_int_value(mrb, Oneshot::MSG_INFO));
	mrb_define_const(mrb, msg, "YESNO", mrb_int_value(mrb, Oneshot::MSG_YESNO));
	mrb_define_const(mrb, msg, "WARN", mrb_int_value(mrb, Oneshot::MSG_WARN));
	mrb_define_const(mrb, msg, "ERR", mrb_int_value(mrb, Oneshot::MSG_ERR));

	// Functions
	mrb_define_module_function(mrb, module, "set_yes_no", oneshotSetYesNo, MRB_ARGS_REQ(2));
	mrb_define_module_function(mrb, module, "msgbox", oneshotMsgBox, MRB_ARGS_ARG(2,1));
	mrb_define_module_function(mrb, module, "textinput", oneshotTextInput, MRB_ARGS_ARG(1,2));
	mrb_define_module_function(mrb, module, "reset_obscured", oneshotResetObscured, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "obscured_cleared?", oneshotObscuredCleared, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "allow_exit", oneshotAllowExit, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "exiting", oneshotExiting, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "shake", oneshotShake, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "crc32", oneshotCRC32, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "obscured_updating=", oneshotSetObscuredUpdating, MRB_ARGS_REQ(1));
}
