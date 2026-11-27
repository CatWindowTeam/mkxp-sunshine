#include <mruby.h>
#include <SDL3/SDL_gamepad.h>

struct ConstDef{
	const char *name;
	mrb_int value;
};

static mrb_value rb_GetGamepadType(mrb_state *mrb, mrb_value self){
	SDL_Gamepad *gamepad = SDL_GetGamepadFromPlayerIndex(0);
	if (gamepad == nullptr)
		return mrb_fixnum_value((mrb_int)SDL_GAMEPAD_TYPE_UNKNOWN);

	return mrb_fixnum_value((mrb_int)SDL_GetGamepadType(gamepad));
}

static mrb_value rb_GetGamepadID(mrb_state *mrb, mrb_value self){
	SDL_Gamepad *gamepad = SDL_GetGamepadFromPlayerIndex(0);
	if (gamepad == nullptr)
		return mrb_nil_value();

	return mrb_fixnum_value((mrb_int)SDL_GetGamepadID(gamepad));
}

static mrb_value rb_GetGamepadGUID(mrb_state *mrb, mrb_value self){
	SDL_Gamepad *gamepad = SDL_GetGamepadFromPlayerIndex(0);
	if (gamepad == nullptr)
		return mrb_nil_value();

	SDL_GUID guid = SDL_GetGamepadGUIDForID(SDL_GetGamepadID(gamepad));

	char buffer[33];
	SDL_GUIDToString(guid, buffer, sizeof(buffer));
	return mrb_str_new_cstr(mrb, buffer);
}

static void defineConsts(mrb_state *mrb, struct RClass *module, const ConstDef *defs, size_t count){
	for (size_t i = 0; i < count; ++i)
		mrb_define_const(mrb, module, defs[i].name, mrb_fixnum_value(defs[i].value));
}

static const ConstDef gamepadTypes[] = {
	{ "UNKNOWN",      SDL_GAMEPAD_TYPE_UNKNOWN },
	{ "STANDART",     SDL_GAMEPAD_TYPE_STANDARD },
	{ "XBOX360",      SDL_GAMEPAD_TYPE_XBOX360 },
	{ "XBOXONE",      SDL_GAMEPAD_TYPE_XBOXONE },
	{ "PS3",          SDL_GAMEPAD_TYPE_PS3 },
	{ "PS4",          SDL_GAMEPAD_TYPE_PS4 },
	{ "PS5",          SDL_GAMEPAD_TYPE_PS5 },
	{ "SWITCH_PRO",   SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO },
	{ "JOYCON_LEFT",  SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT },
	{ "JOYCON_RIGHT", SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT },
	{ "JOYCON_PAIR",  SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR },
	{ "GAMECUBE",     SDL_GAMEPAD_TYPE_GAMECUBE },
};

static const ConstDef gamepadButtons[] = {
	{ "INVALID",        SDL_GAMEPAD_BUTTON_INVALID },
	{ "SOUTH",          SDL_GAMEPAD_BUTTON_SOUTH },
	{ "EAST",           SDL_GAMEPAD_BUTTON_EAST },
	{ "WEST",           SDL_GAMEPAD_BUTTON_WEST },
	{ "NORTH",          SDL_GAMEPAD_BUTTON_NORTH },
	{ "BACK",           SDL_GAMEPAD_BUTTON_BACK },
	{ "GUIDE",          SDL_GAMEPAD_BUTTON_GUIDE },
	{ "START",          SDL_GAMEPAD_BUTTON_START },
	{ "LEFT_STICK",     SDL_GAMEPAD_BUTTON_LEFT_STICK },
	{ "RIGHT_STICK",    SDL_GAMEPAD_BUTTON_RIGHT_STICK },
	{ "LEFT_SHOULDER",  SDL_GAMEPAD_BUTTON_LEFT_SHOULDER },
	{ "RIGHT_SHOULDER", SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER },
	{ "DPAD_UP",        SDL_GAMEPAD_BUTTON_DPAD_UP },
	{ "DPAD_DOWN",      SDL_GAMEPAD_BUTTON_DPAD_DOWN },
	{ "DPAD_LEFT",      SDL_GAMEPAD_BUTTON_DPAD_LEFT },
	{ "DPAD_RIGHT",     SDL_GAMEPAD_BUTTON_DPAD_RIGHT },
	{ "MISC1",          SDL_GAMEPAD_BUTTON_MISC1 },
	{ "RIGHT_PADDLE1",  SDL_GAMEPAD_BUTTON_RIGHT_PADDLE1 },
	{ "LEFT_PADDLE1",   SDL_GAMEPAD_BUTTON_LEFT_PADDLE1 },
	{ "RIGHT_PADDLE2",  SDL_GAMEPAD_BUTTON_RIGHT_PADDLE2 },
	{ "LEFT_PADDLE2",   SDL_GAMEPAD_BUTTON_LEFT_PADDLE2 },
	{ "TOUCHPAD",       SDL_GAMEPAD_BUTTON_TOUCHPAD },
	{ "MISC2",          SDL_GAMEPAD_BUTTON_MISC2 },
	{ "MISC3",          SDL_GAMEPAD_BUTTON_MISC3 },
	{ "MISC4",          SDL_GAMEPAD_BUTTON_MISC4 },
	{ "MISC5",          SDL_GAMEPAD_BUTTON_MISC5 },
	{ "MISC6",          SDL_GAMEPAD_BUTTON_MISC6 },
};

static const ConstDef gamepadAxes[] = {
	{ "INVALID",       SDL_GAMEPAD_AXIS_INVALID },
	{ "LEFTX",         SDL_GAMEPAD_AXIS_LEFTX },
	{ "LEFTY",         SDL_GAMEPAD_AXIS_LEFTY },
	{ "RIGHTX",        SDL_GAMEPAD_AXIS_RIGHTX },
	{ "RIGHTY",        SDL_GAMEPAD_AXIS_RIGHTY },
	{ "LEFT_TRIGGER",  SDL_GAMEPAD_AXIS_LEFT_TRIGGER },
	{ "RIGHT_TRIGGER", SDL_GAMEPAD_AXIS_RIGHT_TRIGGER },
};

void initGamepadBinding(mrb_state *mrb, struct RClass *inputModule){
	struct RClass *typeModule = mrb_define_module_under(mrb, inputModule, "GamepadType");
	mrb_define_module_function(mrb, typeModule, "current_type", rb_GetGamepadType, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, typeModule, "current_id", rb_GetGamepadID, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, typeModule, "current_guid", rb_GetGamepadGUID, MRB_ARGS_NONE());
	defineConsts(mrb, typeModule, gamepadTypes, sizeof(gamepadTypes) / sizeof(gamepadTypes[0]));

	struct RClass *buttonsModule = mrb_define_module_under(mrb, inputModule, "GamepadButton");
	defineConsts(mrb, buttonsModule, gamepadButtons, sizeof(gamepadButtons) / sizeof(gamepadButtons[0]));

	struct RClass *axesModule = mrb_define_module_under(mrb, inputModule, "GamepadAxis");
	defineConsts(mrb, axesModule, gamepadAxes, sizeof(gamepadAxes) / sizeof(gamepadAxes[0]));
}
