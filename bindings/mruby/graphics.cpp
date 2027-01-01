/*
** graphics-binding.cpp
**
** This file is part of mkxp.
**
** Copyright (C) 2013 Jonas Kulla <Nyocurio@gmail.com>
**
** mkxp is free software: you can redistribute it and/or modify
** it under the terms of the GNU General Public License as published by
** the Free Software Foundation, either version 2 of the License, or
** (at your option) any later version.
**
** mkxp is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
** GNU General Public License for more details.
**
** You should have received a copy of the GNU General Public License
** along with mkxp.  If not, see <http://www.gnu.org/licenses/>.
*/

#include "graphics.h"
#include "sharedstate.h"
#include "eventthread.h"
#include "config.h"
#include "signalconnection-binding.h"
#include "binding-types.h"
#include "bitmap.h"
#include "signals/rubydispatcher.h"
#include <mruby.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_platform_defines.h>

static mrb_value graphicsUpdate(mrb_state *mrb, mrb_value self){
	shState->graphics().update();
	#ifdef SDL_PLATFORM_DOS
		//https://wiki.libsdl.org/SDL3/README-dos
		SDL_Delay(0);
	#endif
	return mrb_nil_value();
}

static mrb_value graphicsDeltaTime(mrb_state *mrb, mrb_value self){
	return mrb_float_value(mrb, shState->graphics().deltaTime());
}

static mrb_value graphicsDeltaScaled(mrb_state *mrb, mrb_value self){
	return mrb_float_value(mrb, shState->graphics().deltaTime() * 60.0);
}


//def delta_lerp(a, b, t)
static mrb_value graphicsDeltaLerp(mrb_state *mrb, mrb_value self){
	mrb_float a, b, t;
	mrb_get_args(mrb, "fff", &a, &b, &t);
	//  lerp(a, b, 1.0 - ((1.0 - t) ** Graphics.scaled_delta)) 
	//		-> a + (b - a) * 1.0 - ((1.0 - t) ** Graphics.scaled_delta)
	return mrb_float_value(mrb, a + (b - a) * (1.0 - SDL_powf(1.0 - t, shState->graphics().deltaTime() * 60.0)));
}

static mrb_value graphicsFreeze(mrb_state *mrb, mrb_value self){
	shState->graphics().freeze();
	return mrb_nil_value();
}

static mrb_value graphicsTransition(mrb_state *mrb, mrb_value self){
	mrb_int duration = 8;
	const char *filename = "";
	mrb_int vague = 40;
	mrb_get_args(mrb, "|izi", &duration, &filename, &vague);
	MRUBY_EXCEPTION_HANDLE( shState->graphics().transition(duration, filename, vague); );
	return mrb_nil_value();
}

static mrb_value graphicsFrameReset(mrb_state *mrb, mrb_value self){
	shState->graphics().frameReset();
	return mrb_nil_value();
}

#define DEF_GRA_PROP_I(PropName) \
	static mrb_value graphics##Get##PropName(mrb_state *mrb, mrb_value self){ \
		return mrb_fixnum_value((mrb_int)shState->graphics().get##PropName()); \
	} \
	static mrb_value graphics##Set##PropName(mrb_state *mrb, mrb_value self){ \
		mrb_int value; \
		mrb_get_args(mrb, "i", &value); \
		shState->graphics().set##PropName(value); \
		return mrb_fixnum_value((mrb_int)value); \
	}

#define DEF_GRA_PROP_B(PropName) \
	static mrb_value graphics##Get##PropName(mrb_state *mrb, mrb_value self){ \
		return shState->graphics().get##PropName() ? mrb_true_value() : mrb_false_value(); \
	} \
	static mrb_value graphics##Set##PropName(mrb_state *mrb, mrb_value self){ \
		bool value; \
		mrb_get_args(mrb, "b", &value); \
		shState->graphics().set##PropName(value); \
		return value ? mrb_true_value() : mrb_false_value(); \
	}

static mrb_value graphicsPosX(mrb_state *mrb, mrb_value self){
	return mrb_fixnum_value((mrb_int)shState->graphics().x());
}

static mrb_value graphicsPosY(mrb_state *mrb, mrb_value self){
	return mrb_fixnum_value((mrb_int)shState->graphics().y());
}

static mrb_value graphicsWidth(mrb_state *mrb, mrb_value self){
	return mrb_fixnum_value((mrb_int)shState->graphics().width());
}

static mrb_value graphicsHeight(mrb_state *mrb, mrb_value self){
	return mrb_fixnum_value((mrb_int)shState->graphics().height());
}

static mrb_value graphicsWait(mrb_state *mrb, mrb_value self){
	mrb_int duration;
	mrb_get_args(mrb, "i", &duration);
	shState->graphics().wait(duration);
	return mrb_nil_value();
}

static mrb_value graphicsSetVsync(mrb_state *mrb, mrb_value self){
	mrb_bool vsync;
	mrb_get_args(mrb, "b", &vsync);
	shState->graphics().setVsync(vsync);
	return mrb_nil_value();
}

static mrb_value graphicsFadeout(mrb_state *mrb, mrb_value self){
	mrb_int duration;
	mrb_get_args(mrb, "i", &duration);
	shState->graphics().fadeout(duration);
	return mrb_nil_value();
}

static mrb_value graphicsFadein(mrb_state *mrb, mrb_value self){
	mrb_int duration;
	mrb_get_args(mrb, "i", &duration);
	shState->graphics().fadein(duration);
	return mrb_nil_value();
}

void bitmapInitProps(mrb_state *mrb, Bitmap *b, mrb_value self);

static mrb_value graphicsSnapToBitmap(mrb_state *mrb, mrb_value self){
	Bitmap *result = nullptr;
	MRUBY_EXCEPTION_HANDLE( result = shState->graphics().snapToBitmap(); );
	mrb_value obj = wrapObject(mrb, result, BitmapType);
	bitmapInitProps(mrb, result, obj);
	return obj;
}

static mrb_value graphicsResizeScreen(mrb_state *mrb, mrb_value self){
	mrb_int width, height;
	bool emitSignal = true;
	mrb_get_args(mrb, "ii|b", &width, &height, &emitSignal);
	shState->graphics().resizeScreen(width, height, emitSignal);
	return mrb_nil_value();
}

static mrb_value graphicsMoveScreen(mrb_state *mrb, mrb_value self){
	mrb_int x, y;
	mrb_get_args(mrb, "ii", &x, &y);
	shState->graphics().moveScreen(x, y);
	return mrb_nil_value();
}

static mrb_value graphicsReset(mrb_state *mrb, mrb_value self){
	shState->graphics().reset();
	return mrb_nil_value();
}

DEF_GRA_PROP_I(FrameRate)
DEF_GRA_PROP_I(FrameCount)
DEF_GRA_PROP_I(Brightness)

DEF_GRA_PROP_B(Fullscreen)
DEF_GRA_PROP_B(ShowCursor)
DEF_GRA_PROP_B(Smooth)

#define INIT_GRA_PROP_BIND(PropName, prop_name_s) \
{ \
	mrb_define_module_function(mrb, module, prop_name_s, graphics##Get##PropName, MRB_ARGS_NONE()); \
	mrb_define_module_function(mrb, module, prop_name_s "=", graphics##Set##PropName, MRB_ARGS_REQ(1)); \
}

static void callConnectionProc(mrb_state *mrb, mrb_value proc, int a, int b){
	mrb_value args[] = { mrb_int_value(mrb, a), mrb_int_value(mrb, b) };
	mrb_yield_argv(mrb, proc, 2, args);
}

static mrb_value graphicsWindowMoved(mrb_state *mrb, mrb_value self){
	mrb_value proc;
	mrb_get_args(mrb, "&!", &proc);
	RubyConnection *conn = new RubyConnection();
	mrb_value connObj = wrapRubyConnection(mrb, conn, proc);
	conn->connection = shState->windowSignals.moved.Connect([mrb, proc](int x, int y){
		shState->rubyDispatcher().invoke([mrb, proc, x, y]{
			callConnectionProc(mrb, proc, x, y);
		});
	});
	return connObj;
}

static mrb_value graphicsWindowResized(mrb_state *mrb, mrb_value self){
	mrb_value proc;
	mrb_get_args(mrb, "&!", &proc);
	RubyConnection *conn = new RubyConnection();
	mrb_value connObj = wrapRubyConnection(mrb, conn, proc);
	conn->connection = shState->windowSignals.resized.Connect([mrb, proc](int w, int h){
		shState->rubyDispatcher().invoke([mrb, proc, w, h]{
			callConnectionProc(mrb, proc, w, h);
		});
	});
	return connObj;
}

static mrb_value graphicsViewportResized(mrb_state *mrb, mrb_value self){
	mrb_value proc;
	mrb_get_args(mrb, "&!", &proc);
	RubyConnection *conn = new RubyConnection();
	mrb_value connObj = wrapRubyConnection(mrb, conn, proc);
	conn->connection = shState->graphicsSignals.resized.Connect([mrb, proc](int w, int h){
		callConnectionProc(mrb, proc, w, h);
	});
	return connObj;
}

static mrb_value graphicsGetFOV(mrb_state *mrb, mrb_value self) {
	return mrb_float_value(mrb, (mrb_float)shState->graphics().globalFov);
}

static mrb_value graphicsSetFOV(mrb_state *mrb, mrb_value self){
	mrb_float fov = 0;
	mrb_get_args(mrb, "f", &fov);
	shState->graphics().globalFov = (double)fov;
	return mrb_nil_value();
}

void graphicsBindingInit(mrb_state *mrb){
	struct RClass *module = mrb_define_module(mrb, "Graphics");

	// Signals
	mrb_define_module_function(mrb, module, "window_moved", graphicsWindowMoved, MRB_ARGS_BLOCK());
	mrb_define_module_function(mrb, module, "window_resized", graphicsWindowResized, MRB_ARGS_BLOCK());
	mrb_define_module_function(mrb, module, "viewport_resized", graphicsViewportResized, MRB_ARGS_BLOCK());

	// Functions
	mrb_define_module_function(mrb, module, "x", graphicsPosX, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "y", graphicsPosY, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "width", graphicsWidth, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "height", graphicsHeight, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "wait", graphicsWait, MRB_ARGS_OPT(1));
	mrb_define_module_function(mrb, module, "fadeout", graphicsFadeout, MRB_ARGS_OPT(1));
	mrb_define_module_function(mrb, module, "fadein", graphicsFadein, MRB_ARGS_OPT(1));
	mrb_define_module_function(mrb, module, "snap_to_bitmap", graphicsSnapToBitmap, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "resize_screen", graphicsResizeScreen, MRB_ARGS_ARG(2,1));
	mrb_define_module_function(mrb, module, "move_screen", graphicsMoveScreen, MRB_ARGS_REQ(2));
	mrb_define_module_function(mrb, module, "delta_lerp", graphicsDeltaLerp, MRB_ARGS_REQ(3));
	mrb_define_module_function(mrb, module, "update", graphicsUpdate, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "delta_time", graphicsDeltaTime, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "scaled_delta", graphicsDeltaScaled, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "freeze", graphicsFreeze, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "transition", graphicsTransition, MRB_ARGS_OPT(3));
	mrb_define_module_function(mrb, module, "frame_reset", graphicsFrameReset, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "vsync_mode=", graphicsSetVsync, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "fov", graphicsGetFOV, MRB_ARGS_NONE());
	mrb_define_module_function(mrb, module, "fov=", graphicsSetFOV, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "__reset__", graphicsReset, MRB_ARGS_NONE());

	// Variables
	INIT_GRA_PROP_BIND( FrameRate,  "frame_rate"  );
	INIT_GRA_PROP_BIND( FrameCount, "frame_count" );
	INIT_GRA_PROP_BIND( Brightness, "brightness" );
	INIT_GRA_PROP_BIND( Fullscreen, "fullscreen"  );
	INIT_GRA_PROP_BIND( ShowCursor, "show_cursor" );
	INIT_GRA_PROP_BIND( Smooth,     "smooth"      );
	mrb_define_const(mrb, module, "RESOLUTION_OVERRIDDEN", conf.resolutionOverridden ? mrb_true_value() : mrb_false_value());
}
 
