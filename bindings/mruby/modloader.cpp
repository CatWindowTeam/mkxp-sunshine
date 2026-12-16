#include "logger.h"
#include "modloader.h"
#include "exception.h"
#include <mruby.h>
#include <physfs.h>
#include <vector>

static mrb_value hooks(mrb_state *mrb, mrb_value self){
	const char *path = nullptr;
	mrb_get_args(mrb, "z", &path);

	//https://wiki.icculus.org/PhysicsFS3/PHYSFS_enumerateFiles
	char **rc = PHYSFS_enumerateFiles(path);
	for (char **i = rc; *i != nullptr; i++) {
	    Log("Executing hook: ", *i);

	    PHYSFS_File *file = PHYSFS_openRead(*i);
	    if(!file){
	    	throw Exception("Unable to open ", *i);
	    }
	    std::vector<char> data(PHYSFS_fileLength(file));
	    PHYSFS_sint64 readSize = PHYSFS_readBytes(file, data.data(), data.size());
	    PHYSFS_close(file);
		if(readSize != static_cast<PHYSFS_sint64>(data.size())){
			throw Exception("Failed to read ", path);
		}
	    
	    int arena = mrb_gc_arena_save(mrb);
	    mrb_load_irep_buf(mrb, data.data(), data.size());
	    mrb_gc_arena_restore(mrb, arena);
	    data.clear();
	    data.shrink_to_fit();
	}
	PHYSFS_freeList(rc);
	
	return mrb_nil_value();
}

void ModLoaderBindingInit(mrb_state *mrb){
	struct RClass *klass = mrb_define_module(mrb, "ModLoader");
	mrb_define_module_function(mrb, klass, "exec_hooks", hooks, MRB_ARGS_REQ(1));
	mrb_define_const(mrb, klass, "IS_ENABLED", mrb_bool_value(modloader_is_enabled));
	mrb_define_const(mrb, klass, "COUNT", mrb_fixnum_value(mods_count));
}
