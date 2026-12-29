#include "logger.h"
#include "exception.h"
#include <mruby.h>
#include <physfs.h>
#include <vector>
#include <SDL3/SDL_stdinc.h>

static mrb_value hooks(mrb_state *mrb, mrb_value self){
	const char *path = nullptr;
	mrb_get_args(mrb, "z", &path);

	//https://wiki.icculus.org/PhysicsFS3/PHYSFS_enumerateFiles
	char **rc = PHYSFS_enumerateFiles(path);
	unsigned int buffer_size = sizeof(path) + 256;
	
	for (char **i = rc; *i != nullptr; i++) {
		char *file_path = (char*)SDL_malloc(buffer_size);
		SDL_snprintf(file_path, buffer_size, "%s/%s", path, *i);
	    PHYSFS_File *file = PHYSFS_openRead(file_path);
	    if(!file){
	    	PHYSFS_freeList(rc);
	    	throw Exception("Unable to open ", file_path);
	    }
	    std::vector<char> data(PHYSFS_fileLength(file));
	    PHYSFS_sint64 readSize = PHYSFS_readBytes(file, data.data(), data.size());
	    PHYSFS_close(file);
		if(readSize != static_cast<PHYSFS_sint64>(data.size())){
			PHYSFS_freeList(rc);
			throw Exception("Failed to read ", path);
		}

	    Log("Executing hook: ", file_path);
	    int arena = mrb_gc_arena_save(mrb);
	    mrb_load_nstring(mrb, data.data(), data.size());
	    mrb_gc_arena_restore(mrb, arena);

	    //cleanup
	    data.clear();
	    data.shrink_to_fit();
	    SDL_free(file_path);
	}
	PHYSFS_freeList(rc);
	return mrb_nil_value();
}

void ModLoaderBindingInit(mrb_state *mrb){
	struct RClass *klass = mrb_define_module(mrb, "ModLoader");
	mrb_define_module_function(mrb, klass, "exec_hooks", hooks, MRB_ARGS_REQ(1));
}
