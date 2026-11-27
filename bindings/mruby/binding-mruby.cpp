/*
** binding-mruby.cpp
**
** This file is part of mkxp.
**
** Copyright (C) 2013 - 2021 Amaryllis Kulla <ancurio@mapleshrine.eu>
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

#include <exception>
#include <mruby.h>
#include <zlib.h>
#include <physfs.h>
#include <SDL3/SDL_iostream.h>
#include "SDL3/SDL_stdinc.h"
#include "binding.h"
#include "graphics.h"
#include "meow.h"
#include "sharedstate.h"
#include "eventthread.h"
#include "util.h"
#include "data.h"
#include "binding-utils.h"
#include "filesystem.h"
#include "logger.h"
#include "sound/audio.h"
#include <string>
#include <vector>
#include "module_rpg.mrb.xxd"

static void mrbBindingExecute();
static void mrbBindingTerminate();
static void mrbBindingReset();
static void mrbBindingGC();

ScriptBinding scriptBindingImpl = {
    mrbBindingExecute,
    mrbBindingTerminate,
    mrbBindingReset,
    mrbBindingGC
};

ScriptBinding *scriptBinding = &scriptBindingImpl;

void exceptions_binding(mrb_state *mrb);
void SunshineBindingInit(mrb_state *mrb);
void nikoBindingInit(mrb_state *mrb);
void journalBindingInit(mrb_state *mrb);
void oneshotBindingInit(mrb_state *mrb);
void graphicsBindingInit(mrb_state *mrb);
void wallpaperBindingInit(mrb_state *mrb);
void wallpaperBindingShutdown();
void steamBindingInit(mrb_state *mrb);
void mkxpBindingInit(mrb_state *mrb);
void FileSystemBindingInit(mrb_state *mrb);
void oneshotBindingInit(mrb_state *mrb);
void audioPlaybackBindingInit(mrb_state *mrb);
void audioBindingInit(mrb_state *mrb);
void MarshalBindingInit(mrb_state *mrb);
void LoggerInit(mrb_state *mrb);
void SignalConnectionBindingInit(mrb_state *mrb);
void PhysFS_binding_init(mrb_state *mrb);
void ModLoaderBindingInit(mrb_state *mrb);
void shaderBindingInit(mrb_state *mrb);
void TimeBindingInit(mrb_state *mrb);
void ProfilerBindingInit(mrb_state *mrb);
void keybindingsBindingInit(mrb_state *mrb);
void inputBindingInit(mrb_state *mrb);
void lightmapBindingInit(mrb_state *mrb);
void tilemapBindingInit(mrb_state *mrb);
void windowBindingInit(mrb_state *mrb);
void planeBindingInit(mrb_state *mrb);
void spriteBindingInit(mrb_state *mrb);
void viewportBindingInit(mrb_state *mrb);
void tableBindingInit(mrb_state *mrb);
void etcBindingInit(mrb_state *mrb);
void fontBindingInit(mrb_state *mrb);
void bitmapBindingInit(mrb_state *mrb);

const char* stringify_object(mrb_state *mrb, mrb_value *obj) {
	if (mrb_string_p(*obj))
		return mrb_string_value_cstr(mrb, obj);

	auto sym = mrb_intern_lit(mrb, "to_s");
	if (mrb_respond_to(mrb, *obj, sym)) {
		auto val = mrb_funcall(mrb, *obj, "to_s", 0);
		if(mrb->exc) {
			mrb_clear_error(mrb);
			return nullptr;
		}

		if (mrb_string_p(*obj))
			return mrb_string_value_cstr(mrb, &val);
	}

	return nullptr;
}

static void initCommonSymbols(mrb_state *mrb){
	static const char *names[CommonSymbolsMax] = {
		"font", "viewport", "bitmap", "color", "out_color", "tone", "rect", "src_rect",
		"tilemap", "tileset", "autotiles", "map_data", "flash_data", "priorities",
		"windowskin", "contents", "cursor_rect", "path", "array", "default_color",
		"default_out_color", "children", "_mkxp_dispose_alias"
	};
	MRBBindingData *data = getMrbData(mrb);
	for (int i = 0; i < CommonSymbolsMax; ++i)
		data->symbols[i] = mrb_intern_cstr(mrb, names[i]);
}

static void mrbBindingInit(mrb_state *mrb){
	int arena = mrb_gc_arena_save(mrb);
	initCommonSymbols(mrb);
	exceptions_binding(mrb);
	SunshineBindingInit(mrb);
	nikoBindingInit(mrb);
	journalBindingInit(mrb);
	oneshotBindingInit(mrb);
	graphicsBindingInit(mrb);
	wallpaperBindingInit(mrb);
	steamBindingInit(mrb);
	mkxpBindingInit(mrb);
	FileSystemBindingInit(mrb);
	audioPlaybackBindingInit(mrb);
	audioBindingInit(mrb);
	tableBindingInit(mrb);
	etcBindingInit(mrb);
	fontBindingInit(mrb);
	bitmapBindingInit(mrb);
	MarshalBindingInit(mrb);
	LoggerInit(mrb);
	SignalConnectionBindingInit(mrb);
	PhysFS_binding_init(mrb);
	ModLoaderBindingInit(mrb);
	shaderBindingInit(mrb);
	TimeBindingInit(mrb);
	ProfilerBindingInit(mrb);
	keybindingsBindingInit(mrb);
	inputBindingInit(mrb);
	lightmapBindingInit(mrb);
	tilemapBindingInit(mrb);
	windowBindingInit(mrb);
	planeBindingInit(mrb);
	spriteBindingInit(mrb);
	viewportBindingInit(mrb);
	mrb_gc_arena_restore(mrb, arena);
}

static const char *mrbValueString(mrb_value value){
	return mrb_string_p(value) ? RSTRING_PTR(value) : 0;
}

static void checkException(mrb_state *mrb) {}

static bool isExceptionOfClass(mrb_state *mrb, struct RClass *klass){
	return mrb->exc && mrb_obj_is_kind_of(mrb, mrb_obj_value(mrb->exc), klass);
}

static void showException(mrb_state *mrb){
	mrb_value exc = mrb_obj_value(mrb->exc);
	mrb->exc = nullptr;

	std::string name = mrb_obj_classname(mrb, exc);
	mrb_value message = mrb_obj_as_string(mrb, mrb_funcall(mrb, exc, "message", 0));
	std::string text(RSTRING_PTR(message), RSTRING_LEN(message));
	mrb_value backtrace = mrb_funcall(mrb, exc, "backtrace", 0);

	std::string location;
	Log(name, ": ", text);
	if (mrb_array_p(backtrace)){
		for (mrb_int i = 0; i < RARRAY_LEN(backtrace); ++i){
			mrb_value line = mrb_obj_as_string(mrb, mrb_ary_entry(backtrace, i));
			std::string entry(RSTRING_PTR(line), RSTRING_LEN(line));
			if (i == 0)
				location = entry;
			Log("\tfrom ", entry);
		}
	}

	ErrorMsg("%s: %s occured. %s", location.c_str(), name.c_str(), text.c_str());
}

static void processReset(){
	shState->graphics().reset();
	shState->audio().reset();
	shState->rtData().rqReset.clear();
	shState->graphics().repaintWait(shState->rtData().rqResetFinish, false);
}

static void runScripts(mrb_state *mrb, mrb_ccontext *cxt, const std::vector<char> &scripts){
	MRBBindingData *data = getMrbData(mrb);
	while (true){
		mrb_load_irep_buf_cxt(mrb, scripts.data(), scripts.size(), cxt);
		if (!isExceptionOfClass(mrb, data->exc[MrbExcReset]))
			break;
		mrb->exc = nullptr;
		processReset();
	}

	if (mrb->exc && !isExceptionOfClass(mrb, data->shudownExc))
		showException(mrb);
}

static void mrbBindingExecute() {
	mrb_state *mrb = mrb_open();
	shState->setBindingData(mrb);

	mrb_ccontext *cxt = mrb_ccontext_new(mrb);
	try{
		mrb->ud = SDL_calloc(1, sizeof(MRBBindingData));
		if(!mrb->ud)
			throw std::runtime_error("failed to allocate binding data");

		mrbBindingInit(mrb);
		mrb_load_irep_buf_cxt(mrb, module_rpg_mrb, module_rpg_mrb_len, cxt);
		if(mrb->exc){
			showException(mrb);
			throw std::runtime_error("failed to load RPG module bytecode");
		}

		if(!shState->fileSystem().exists("Data/Scripts.mrb"))
			throw std::runtime_error("Unable to open Scripts.mrb");

		PHYSFS_File *scriptsFile = PHYSFS_openRead("Data/Scripts.mrb");
		NULL_CHECK(scriptsFile);

		std::vector<char> scripts(PHYSFS_fileLength(scriptsFile));
		PHYSFS_sint64 readSize = PHYSFS_readBytes(scriptsFile, scripts.data(), scripts.size());
		PHYSFS_close(scriptsFile);
		if(readSize != static_cast<PHYSFS_sint64>(scripts.size()))
			throw std::runtime_error("failed to read Scripts.mrb");

		runScripts(mrb, cxt, scripts);
	}catch(const std::exception& e) {
		ErrorMsg("%s", e.what());
	}catch(const Exception& e) {
		ErrorMsg("%s", e.msg.c_str());
	}

	if (mrb->ud){
		SDL_free(mrb->ud);
		mrb->ud = nullptr;
	}

	mrb_ccontext_free(mrb, cxt);
	shState->rtData().rqTermAck.set();
	shState->setBindingData(nullptr);
	mrb_close(mrb);
}

static void mrbBindingTerminate() {
	wallpaperBindingShutdown();
	mrb_state* mrb = static_cast<mrb_state*>(shState->bindingData());
	if(mrb)
		mrb_raise(mrb, ((MRBBindingData*)mrb->ud)->shudownExc, "termination requested");
}

static void mrbBindingReset(){
	mrb_state* mrb = static_cast<mrb_state*>(shState->bindingData());
	if(mrb)
		mrb_raise(mrb, getMrbData(mrb)->exc[MrbExcReset], "reset requested");
}

static void mrbBindingGC() {
	mrb_state* mrb = static_cast<mrb_state*>(shState->bindingData());
	if(mrb)
		mrb_full_gc(mrb);
}
