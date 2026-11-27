#include "logger.h"
#include "modloader.h"
#include <mruby.h>
#include <physfs.h>
#include <string>
#include <vector>

static mrb_value toRubyArray(mrb_state *mrb, const std::vector<std::string> &vec){
	mrb_value ary = mrb_ary_new_capa(mrb, vec.size());
	for (const std::string &s : vec)
		mrb_ary_push(mrb, ary, mrb_str_new_cstr(mrb, s.c_str()));
	return ary;
}

static mrb_value hooks(mrb_state *mrb, mrb_value self){
	const char *path = nullptr;
	mrb_get_args(mrb, "|z!", &path);
	std::string hook_path = path ? path : "hooks";

	std::vector<std::string> files;
	if (!PHYSFS_exists(hook_path.c_str()))
		return toRubyArray(mrb, files);

	PHYSFS_Stat dir_stat{};
	if (PHYSFS_stat(hook_path.c_str(), &dir_stat) == 0 || dir_stat.filetype != PHYSFS_FILETYPE_DIRECTORY)
		return toRubyArray(mrb, files);

	char **list = PHYSFS_enumerateFiles(hook_path.c_str());
	if (list == nullptr)
		return toRubyArray(mrb, files);

	for (char **entry = list; *entry != nullptr; ++entry){
		std::string name = *entry;
		std::string full_path = hook_path;
		if (!full_path.empty() && full_path.back() != '/')
			full_path += '/';

		full_path += name;
		PHYSFS_Stat file_stat{};
		if (PHYSFS_stat(full_path.c_str(), &file_stat) == 0)
			continue;

		if (file_stat.filetype != PHYSFS_FILETYPE_REGULAR)
			continue;

		if (name.size() < 3 || name.compare(name.size() - 3, 3, ".rb") != 0)
			continue;

		Log("Executing hook: ", full_path);
		files.push_back(full_path);
	}
	PHYSFS_freeList(list);
	return toRubyArray(mrb, files);
}

void ModLoaderBindingInit(mrb_state *mrb){
	struct RClass *klass = mrb_define_module(mrb, "ModLoader");
	mrb_define_module_function(mrb, klass, "hooks", hooks, MRB_ARGS_OPT(1));
	mrb_define_const(mrb, klass, "IS_ENABLED", mrb_bool_value(modloader_is_enabled));
	mrb_define_const(mrb, klass, "COUNT", mrb_fixnum_value(mods_count));
	mrb_define_const(mrb, klass, "PRELOAD_SCRIPTS_COUNT", mrb_fixnum_value(preloaded_script_count));
}
