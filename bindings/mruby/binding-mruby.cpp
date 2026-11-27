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
	mkxpBindingInit(mrb);
	FileSystemBindingInit(mrb);
	oneshotBindingInit(mrb);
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
			mrb_value dbg = mrb_inspect(mrb, mrb_obj_value(mrb->exc));
			throw std::runtime_error(std::string("failed to load RPG module bytecode: ") + RSTRING_CSTR(mrb, dbg));
		}

		MRBBindingData* bindingData = static_cast<MRBBindingData*>(mrb->ud);
		if(!shState->fileSystem().exists("Data/Scripts.mrb")){
			throw std::runtime_error("Unable to open Scripts.mrb");
		}else{
			PHYSFS_file* scripts_file = PHYSFS_openRead("Data/Scripts.mrb");
			NULL_CHECK(scripts_file);

			PHYSFS_sint64 scripts_size = PHYSFS_fileLength(scripts_file);

			char* scripts = (char*)SDL_malloc(scripts_size);
			NULL_CHECK(scripts);

			int scripts_len = PHYSFS_read(scripts_file, scripts, 1, scripts_size);
			mrb_load_irep_buf_cxt(mrb, scripts, scripts_len, cxt);
			SDL_free(scripts);
			if(mrb->exc){
				mrb_value dbg = mrb_inspect(mrb, mrb_obj_value(mrb->exc));
				fprintf(stderr, "SCRIPT EXCEPTION: %s\n", RSTRING_CSTR(mrb, dbg));
				mrb_value excObj = mrb_obj_value(mrb->exc);
				mrb->exc = nullptr;
				mrb_value bt = mrb_funcall_id(mrb, excObj, mrb_intern_lit(mrb, "backtrace"), 0);
				for(mrb_int i = 0; mrb_array_p(bt) && i < RARRAY_LEN(bt) && i < 15; ++i){
					mrb_value line = mrb_ary_entry(bt, i);
					fprintf(stderr, "  %s\n", RSTRING_CSTR(mrb, line));
				}
			}
		}
	}catch(const std::exception& e) {
		set_crash_info(e.what());
	}catch(const Exception& e) {
		fprintf(stderr, "ENGINE EXCEPTION: %s\n", e.msg.c_str());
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
	mrb_state* mrb = static_cast<mrb_state*>(shState->bindingData());
	if(mrb)
		mrb_raise(mrb, ((MRBBindingData*)mrb->ud)->shudownExc, "termination requested");
}

static void mrbBindingReset(){}

static void mrbBindingGC() {
	mrb_state* mrb = static_cast<mrb_state*>(shState->bindingData());
	if(mrb)
		mrb_full_gc(mrb);
}
