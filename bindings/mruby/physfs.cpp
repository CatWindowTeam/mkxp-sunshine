#include <physfs.h>
#include <mruby.h>
#include <string>
#include <vector>
#include "meow.h"

static mrb_value rb_PhysFS_Exist(mrb_state *mrb, mrb_value self){
	const char *path;
	mrb_get_args(mrb, "z", &path);
	return mrb_bool_value(PHYSFS_exists(path) > 0);
}

static mrb_value rb_PhysFS_Directory(mrb_state *mrb, mrb_value self){
	const char *path;
	mrb_get_args(mrb, "z", &path);
	return mrb_bool_value(PHYSFS_isDirectory(path) > 0);
}

static std::vector<char> loadFully(const char *path){
	PHYSFS_File *file = PHYSFS_openRead(path);
	if (!file){
		WarnMsg("Failed to load PhysFS file %s", path);
		return {};
	}
	const auto length = PHYSFS_fileLength(file);
	std::vector<char> buffer;
	if (length > 0){
		buffer.resize(static_cast<std::size_t>(length));
		const auto got = PHYSFS_readBytes(file, buffer.data(), static_cast<PHYSFS_uint64>(length));
		if (got != length && !PHYSFS_eof(file))
			WarnMsg("PhysFS readBytes failed for '%s'", path);
		buffer.resize(static_cast<std::size_t>(got));
	}
	PHYSFS_close(file);
	return buffer;
}

static mrb_value rb_PhysFS_Read(mrb_state *mrb, mrb_value self){
	const char *path;
	mrb_get_args(mrb, "z", &path);
	const std::vector<char> buf = loadFully(path);
	return mrb_str_new(mrb, buf.data(), buf.size());
}

void PhysFS_binding_init(mrb_state *mrb){
	struct RClass *module = mrb_define_module(mrb, "PhysFS");
	mrb_define_class_under(mrb, module, "Error", mrb_class_get(mrb, "StandardError"));
	mrb_define_module_function(mrb, module, "exist?", rb_PhysFS_Exist, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "directory?", rb_PhysFS_Directory, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, module, "read", rb_PhysFS_Read, MRB_ARGS_REQ(1));
}
