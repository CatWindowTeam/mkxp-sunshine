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
#include "config.h"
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

struct ScriptEntry{
	std::string name;
	std::string code;
};

static std::vector<char> readGameFile(const std::string &path){
	PHYSFS_File *file = PHYSFS_openRead(path.c_str());
	if(!file)
		throw std::runtime_error("Unable to open " + path);

	std::vector<char> data(PHYSFS_fileLength(file));
	PHYSFS_sint64 readSize = PHYSFS_readBytes(file, data.data(), data.size());
	PHYSFS_close(file);
	if(readSize != static_cast<PHYSFS_sint64>(data.size()))
		throw std::runtime_error("Failed to read " + path);
	return data;
}

static std::string inflateScript(const std::string &name, const char *data, size_t length){
	std::string out(0x1000, '\0');
	while(true){
		uLongf outLength = out.size();
		int result = uncompress(reinterpret_cast<Bytef*>(&out[0]), &outLength, reinterpret_cast<const Bytef*>(data), length);
		if(result == Z_OK){
			out.resize(outLength);
			return out;
		}
		if(result != Z_BUF_ERROR)
			throw std::runtime_error("Error decoding script '" + name + "'");
		out.resize(out.size() * 2);
	}
}

static std::vector<ScriptEntry> decodeScriptPack(mrb_state *mrb, const std::vector<char> &pack){
	mrb_value marshal = mrb_obj_value(mrb_module_get(mrb, "Marshal"));
	mrb_value array = mrb_funcall(mrb, marshal, "load", 1, mrb_str_new(mrb, pack.data(), pack.size()));
	if(mrb->exc){
		showException(mrb);
		throw std::runtime_error("Failed to read script data");
	}
	if(!mrb_array_p(array))
		throw std::runtime_error("Failed to read script data");

	std::vector<ScriptEntry> scripts;
	for(mrb_int i = 0; i < RARRAY_LEN(array); ++i){
		mrb_value script = mrb_ary_entry(array, i);
		if(!mrb_array_p(script) || RARRAY_LEN(script) < 3)
			continue;

		mrb_value name = mrb_ary_entry(script, 1);
		mrb_value code = mrb_ary_entry(script, 2);
		if(!mrb_string_p(name) || !mrb_string_p(code))
			continue;

		std::string scriptName(RSTRING_PTR(name), RSTRING_LEN(name));
		scripts.push_back({scriptName, inflateScript(scriptName, RSTRING_PTR(code), RSTRING_LEN(code))});
	}
	return scripts;
}

static void runScriptPack(mrb_state *mrb, const std::vector<ScriptEntry> &scripts){
	for(const ScriptEntry &script : scripts){
		int arena = mrb_gc_arena_save(mrb);
		mrb_ccontext *cxt = mrb_ccontext_new(mrb);
		mrb_ccontext_filename(mrb, cxt, script.name.c_str());
		mrb_load_nstring_cxt(mrb, script.code.data(), script.code.size(), cxt);
		mrb_ccontext_free(mrb, cxt);
		mrb_gc_arena_restore(mrb, arena);
		if(mrb->exc)
			return;
	}
}

static void runScripts(mrb_state *mrb, mrb_ccontext *cxt){
	const std::string &path = conf.game.scripts;
	if(!shState->fileSystem().exists(path.c_str()))
		throw std::runtime_error("Unable to open " + path);

	std::vector<char> data = readGameFile(path);
	bool bytecode = path.size() >= 4 && path.compare(path.size() - 4, 4, ".mrb") == 0;
	std::vector<ScriptEntry> scripts;
	if(!bytecode)
		scripts = decodeScriptPack(mrb, data);

	MRBBindingData *bindingData = getMrbData(mrb);
	while(true){
		if(bytecode)
			mrb_load_irep_buf_cxt(mrb, data.data(), data.size(), cxt);
		else
			runScriptPack(mrb, scripts);

		if(!isExceptionOfClass(mrb, bindingData->exc[MrbExcReset]))
			break;
		mrb->exc = nullptr;
		processReset();
	}

	if(isExceptionOfClass(mrb, bindingData->shudownExc) || isExceptionOfClass(mrb, mrb_class_get(mrb, "SystemExit")))
		mrb->exc = nullptr;
	if(mrb->exc)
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

		runScripts(mrb, cxt);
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
