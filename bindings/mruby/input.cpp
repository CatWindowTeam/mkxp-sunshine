#include "input.h"
#include "sharedstate.h"
#include "binding-utils.h"
#include "keybindings-binding.h"
#include "util.h"
#include "eventthread.h"
#include "logger.h"
#include <vector>
#include <cstdlib>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_gamepad.h>

void initGamepadBinding(mrb_state *mrb, struct RClass *inputModule);

static mrb_value inputUpdate(mrb_state *mrb, mrb_value self){
	shState->input().update();
	return mrb_nil_value();
}

static mrb_value inputSetMouseEnabled(mrb_state *mrb, mrb_value self){
	mrb_bool value;
	mrb_get_args(mrb, "b", &value);
	EventThread::mouseEnabled = value;
	return mrb_nil_value();
}

static mrb_value inputGetMouseEnabled(mrb_state *mrb, mrb_value self){
	return mrb_bool_value(EventThread::mouseEnabled);
}

static mrb_value inputSetGamepadEnabled(mrb_state *mrb, mrb_value self){
	mrb_bool value;
	mrb_get_args(mrb, "b", &value);
	EventThread::gamepadEnabled = value;
	return mrb_nil_value();
}

static mrb_value inputGetGamepadEnabled(mrb_state *mrb, mrb_value self){
	return mrb_bool_value(EventThread::gamepadEnabled);
}

static int getButtonArg(mrb_state *mrb){
	mrb_value arg;
	mrb_get_args(mrb, "o", &arg);
	if (mrb_integer_p(arg))
		return mrb_integer(arg);

	return 0;
}

static mrb_value inputPress(mrb_state *mrb, mrb_value self){
	return mrb_bool_value(shState->input().isPressed(getButtonArg(mrb)));
}

static mrb_value inputTrigger(mrb_state *mrb, mrb_value self){
	return mrb_bool_value(shState->input().isTriggered(getButtonArg(mrb)));
}

static mrb_value inputRepeat(mrb_state *mrb, mrb_value self){
	return mrb_bool_value(shState->input().isRepeated(getButtonArg(mrb)));
}

static mrb_value inputDir4(mrb_state *mrb, mrb_value self){
	return mrb_fixnum_value(shState->input().dir4Value());
}

static mrb_value inputDir8(mrb_state *mrb, mrb_value self){
	return mrb_fixnum_value(shState->input().dir8Value());
}

static mrb_value inputMouseX(mrb_state *mrb, mrb_value self){
	return mrb_fixnum_value(shState->input().mouseX());
}

static mrb_value inputMouseY(mrb_state *mrb, mrb_value self){
	return mrb_fixnum_value(shState->input().mouseY());
}

static mrb_value inputWheelX(mrb_state *mrb, mrb_value self){
	return mrb_float_value(mrb, shState->input().wheelX());
}

static mrb_value inputWheelY(mrb_state *mrb, mrb_value self){
	return mrb_float_value(mrb, shState->input().wheelY());
}

static mrb_value inputWheelFlipped(mrb_state *mrb, mrb_value self){
	return mrb_bool_value(shState->input().wheelFlipped());
}

static mrb_value inputQuit(mrb_state *mrb, mrb_value self){
	return mrb_bool_value(shState->input().hasQuit());
}

static mrb_value getKeyName(mrb_state *mrb, mrb_value self){
	mrb_int key = 0;
	mrb_get_args(mrb, "i", &key);
	if (key >= 0 && key < SDL_Scancode::SDL_SCANCODE_COUNT)
		return mrb_str_new_cstr(mrb, SDL_GetKeyName(SDL_GetKeyFromScancode(static_cast<SDL_Scancode>(key), SDL_KMOD_NONE, false)));

	return mrb_str_new_cstr(mrb, SDL_GetKeyName(SDLK_UNKNOWN));
}

static mrb_value keyPress(mrb_state *mrb, mrb_value self){
	mrb_int key = 0;
	mrb_get_args(mrb, "i", &key);
	if (key >= 0 && key < SDL_Scancode::SDL_SCANCODE_COUNT)
		return mrb_bool_value(EventThread::keyStates[key]);

	return mrb_false_value();
}

static mrb_value getPressedKey(mrb_state *mrb, mrb_value self){
	short pressedKey = 0;
	for (; pressedKey < SDL_Scancode::SDL_SCANCODE_COUNT && !EventThread::keyStates[pressedKey]; pressedKey++);
	return pressedKey == SDL_Scancode::SDL_SCANCODE_COUNT ? mrb_nil_value() : mrb_fixnum_value(pressedKey);
}

static mrb_value getKeyFromName(mrb_state *mrb, mrb_value self){
	const char *name;
	mrb_get_args(mrb, "z", &name);
	return mrb_fixnum_value(SDL_GetScancodeFromName(name));
}

static mrb_value getGamepadButtonName(mrb_state *mrb, mrb_value self){
	mrb_int key = 0;
	mrb_get_args(mrb, "i", &key);
	if (key >= 0 && key < SDL_GamepadButton::SDL_GAMEPAD_BUTTON_COUNT)
		return mrb_str_new_cstr(mrb, SDL_GetGamepadStringForButton(static_cast<SDL_GamepadButton>(key)));

	return mrb_str_new_lit(mrb, "Invalid");
}

static mrb_value gamepadButtonPress(mrb_state *mrb, mrb_value self){
	mrb_int key = 0;
	mrb_get_args(mrb, "i", &key);
	if (key >= 0 && key < SDL_GamepadButton::SDL_GAMEPAD_BUTTON_COUNT)
		return mrb_bool_value(EventThread::gcState.buttons[key]);

	return mrb_false_value();
}

static mrb_value getPressedGamepadButton(mrb_state *mrb, mrb_value self){
	short pressedKey = 0;
	for (; pressedKey < SDL_GamepadButton::SDL_GAMEPAD_BUTTON_COUNT && !EventThread::gcState.buttons[pressedKey]; pressedKey++);
	return pressedKey == SDL_GamepadButton::SDL_GAMEPAD_BUTTON_COUNT ? mrb_nil_value() : mrb_fixnum_value(pressedKey);
}

static mrb_value getGamepadButtonFromName(mrb_state *mrb, mrb_value self){
	const char *name;
	mrb_get_args(mrb, "z", &name);
	return mrb_fixnum_value(SDL_GetGamepadButtonFromString(name));
}

static mrb_value getGamepadAxisName(mrb_state *mrb, mrb_value self){
	mrb_int key = 0;
	mrb_get_args(mrb, "i", &key);
	if (key >= 0 && key < SDL_GamepadAxis::SDL_GAMEPAD_AXIS_COUNT)
		return mrb_str_new_cstr(mrb, SDL_GetGamepadStringForAxis(static_cast<SDL_GamepadAxis>(key)));

	return mrb_str_new_lit(mrb, "Invalid");
}

static mrb_value getGamepadAxisPressure(mrb_state *mrb, mrb_value self){
	mrb_int key = 0;
	mrb_get_args(mrb, "i", &key);
	if (key >= 0 && key < SDL_GamepadAxis::SDL_GAMEPAD_AXIS_COUNT)
		return mrb_fixnum_value(EventThread::gcState.axes[key]);

	return mrb_fixnum_value(0);
}

static mrb_value getActiveGamepadAxis(mrb_state *mrb, mrb_value self){
	mrb_int deadzone = 16000;
	mrb_get_args(mrb, "|i", &deadzone);
	short pressedKey = 0;
	for (; pressedKey < SDL_GamepadAxis::SDL_GAMEPAD_AXIS_COUNT && (EventThread::gcState.axes[pressedKey] <= -32768 || std::abs(EventThread::gcState.axes[pressedKey]) < deadzone); pressedKey++);
	return pressedKey == SDL_GamepadAxis::SDL_GAMEPAD_AXIS_COUNT ? mrb_nil_value() : mrb_fixnum_value(pressedKey);
}

static mrb_value getGamepadAxisFromName(mrb_state *mrb, mrb_value self){
	const char *name;
	mrb_get_args(mrb, "z", &name);
	return mrb_fixnum_value(SDL_GetGamepadAxisFromString(name));
}

static mrb_value setBinding(mrb_state *mrb, mrb_value self){
	mrb_value arr;
	mrb_int target;
	mrb_get_args(mrb, "Ai", &arr, &target);

	std::vector<SourceDesc> result;
	result.reserve(RARRAY_LEN(arr));

	for (mrb_int i = 0; i < RARRAY_LEN(arr); ++i){
		SourceDesc *src = static_cast<SourceDesc*>(mrb_data_check_get_ptr(mrb, mrb_ary_entry(arr, i), &sourceDesc_type));
		if (!src)
			continue;

		result.push_back(*src);
	}

	shState->input().setBinding(result, static_cast<Input::ButtonCode>(target));
	return mrb_nil_value();
}

static mrb_value setLED(mrb_state *mrb, mrb_value self){
	mrb_int r, g, b;
	mrb_get_args(mrb, "iii", &r, &g, &b);
	if (gc != nullptr)
		if (!SDL_SetGamepadLED(gc, r, g, b))
			Log("failed to set gamepad led for gamepad ", SDL_GetGamepadName(gc), ": ", SDL_GetError());

	return mrb_nil_value();
}

static mrb_value rumble(mrb_state *mrb, mrb_value self){
	mrb_float low, high;
	mrb_int duration;
	mrb_get_args(mrb, "ffi", &low, &high, &duration);
	Uint16 lowFreq = low * 65535;
	Uint16 highFreq = high * 65535;
	if (gc != nullptr)
		if (!SDL_RumbleGamepad(gc, lowFreq, highFreq, duration))
			Log("failed to rumble gamepad ", SDL_GetGamepadName(gc), ": ", SDL_GetError());

	return mrb_nil_value();
}

struct{
	const char *str;
	Input::ButtonCode val;
}
static buttonCodes[] = {
	{ "NONE",        Input::None        },
	{ "DOWN",        Input::Down        },
	{ "LEFT",        Input::Left        },
	{ "RIGHT",       Input::Right       },
	{ "UP",          Input::Up          },
	{ "ACTION",      Input::Action      },
	{ "CANCEL",      Input::Cancel      },
	{ "MENU",        Input::Menu        },
	{ "ITEMS",       Input::Items       },
	{ "RUN",         Input::Run         },
	{ "DEACTIVATE",  Input::Deactivate  },
	{ "DEBUGACTION", Input::DebugAction },
	{ "L",           Input::L           },
	{ "R",           Input::R           },
	{ "F5",          Input::F5          },
	{ "F6",          Input::F6          },
	{ "F7",          Input::F7          },
	{ "F8",          Input::F8          },
	{ "F9",          Input::F9          },
	{ "MOUSELEFT",   Input::MouseLeft   },
	{ "MOUSEMIDDLE", Input::MouseMiddle },
	{ "MOUSERIGHT",  Input::MouseRight  },
};

void inputBindingInit(mrb_state *mrb){
	struct RClass *module = mrb_define_module(mrb, "Input");
	initGamepadBinding(mrb, module);

	mrb_define_module_function(mrb, module, "update", inputUpdate, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "mouse_enabled=", inputSetMouseEnabled, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "mouse_enabled?", inputGetMouseEnabled, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "gamepad_enabled=", inputSetGamepadEnabled, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "gamepad_enabled?", inputGetGamepadEnabled, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "press?", inputPress, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "trigger?", inputTrigger, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "repeat?", inputRepeat, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "dir4", inputDir4, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "dir8", inputDir8, MRB_ARGS_NONE());

	mrb_define_module_function(mrb, module, "key_name", getKeyName, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "key_press?", keyPress, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "pressed_key", getPressedKey, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "key_from_name", getKeyFromName, MRB_ARGS_REQ(1));
	mrb_define_const(mrb, module, "KEYS_COUNT", mrb_fixnum_value(SDL_Scancode::SDL_SCANCODE_COUNT - 1));

	mrb_define_module_function(mrb, module, "c_button_name", getGamepadButtonName, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "c_button_press?", gamepadButtonPress, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "pressed_c_button", getPressedGamepadButton, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "c_button_from_name", getGamepadButtonFromName, MRB_ARGS_REQ(1));
	mrb_define_const(mrb, module, "GAMEPAD_BUTTONS_COUNT", mrb_fixnum_value(SDL_GamepadButton::SDL_GAMEPAD_BUTTON_COUNT - 1));

	mrb_define_module_function(mrb, module, "c_axis_name", getGamepadAxisName, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "c_axis_pressure", getGamepadAxisPressure, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "active_c_axis", getActiveGamepadAxis, MRB_ARGS_OPT(1));
	mrb_define_module_function(mrb, module, "c_axis_from_name", getGamepadAxisFromName, MRB_ARGS_REQ(1));
	mrb_define_const(mrb, module, "GAMEPAD_AXIS_COUNT", mrb_fixnum_value(SDL_GamepadAxis::SDL_GAMEPAD_AXIS_COUNT - 1));

	mrb_define_module_function(mrb, module, "set_binding", setBinding, MRB_ARGS_REQ(2));

	mrb_define_module_function(mrb, module, "set_led", setLED, MRB_ARGS_REQ(3));
	mrb_define_module_function(mrb, module, "vibrate", rumble, MRB_ARGS_REQ(3));

	mrb_define_module_function(mrb, module, "mouse_x", inputMouseX, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "mouse_y", inputMouseY, MRB_ARGS_NONE());

	mrb_define_module_function(mrb, module, "wheel_x", inputWheelX, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "wheel_y", inputWheelY, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "wheel_flipped", inputWheelFlipped, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "quit?", inputQuit, MRB_ARGS_NONE());

	for (size_t i = 0; i < ARRAY_SIZE(buttonCodes); ++i)
		mrb_define_const(mrb, module, buttonCodes[i].str, mrb_fixnum_value(buttonCodes[i].val));
}
