#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_timer.h>
#include <mruby.h>
#include <physfs.h>
#include <filesystem>
#include <string>
#include "binding-utils.h"

struct FileHandle{
	SDL_IOStream *ops;
	std::string path;
};

mrb_value timeFromSDL(mrb_state *mrb, SDL_Time ns);

static void fileHandleFree(mrb_state *mrb, void *ptr){
	FileHandle *handle = static_cast<FileHandle*>(ptr);
	if (handle->ops)
		SDL_CloseIO(handle->ops);
	delete handle;
}

static const mrb_data_type FileType = { "File", fileHandleFree };

static void raiseNoEntry(mrb_state *mrb, const char *path){
	mrb_raise(mrb, getMrbData(mrb)->exc[MrbExcENOENT], path);
}

static void raiseIO(mrb_state *mrb, const char *message){
	mrb_raise(mrb, getMrbData(mrb)->exc[MrbExcIO], message);
}

static bool pathExists(const char *path){
	return SDL_GetPathInfo(path, nullptr);
}

static SDL_IOStream *openStream(mrb_state *mrb, mrb_value self){
	FileHandle *handle = getPrivateData<FileHandle>(mrb, self, FileType);
	if (!handle->ops)
		raiseIO(mrb, "closed stream");
	return handle->ops;
}

static mrb_value readStream(mrb_state *mrb, SDL_IOStream *ops, mrb_int length){
	mrb_value result = mrb_str_new(mrb, nullptr, 0);
	char buffer[16384];
	while (length != 0){
		size_t wanted = sizeof(buffer);
		if (length > 0 && (size_t)length < wanted)
			wanted = (size_t)length;
		size_t count = SDL_ReadIO(ops, buffer, wanted);
		if (count == 0)
			break;
		mrb_str_cat(mrb, result, buffer, count);
		if (length > 0)
			length -= (mrb_int)count;
	}
	return result;
}

static mrb_value readPhysFS(mrb_state *mrb, const char *path){
	PHYSFS_File *file = PHYSFS_openRead(path);
	if (!file)
		raiseNoEntry(mrb, path);

	mrb_value result = mrb_str_new(mrb, nullptr, 0);
	char buffer[16384];
	PHYSFS_sint64 count;
	while ((count = PHYSFS_readBytes(file, buffer, sizeof(buffer))) > 0)
		mrb_str_cat(mrb, result, buffer, (size_t)count);
	PHYSFS_close(file);
	if (count < 0)
		raiseIO(mrb, path);
	return result;
}

static mrb_value readWholeFile(mrb_state *mrb, const char *path){
	SDL_IOStream *ops = SDL_IOFromFile(path, "rb");
	if (!ops)
		return readPhysFS(mrb, path);

	mrb_value result = readStream(mrb, ops, -1);
	SDL_CloseIO(ops);
	return result;
}

static mrb_value fileInitialize(mrb_state *mrb, mrb_value self){
	const char *path;
	const char *mode = "r";
	mrb_get_args(mrb, "z|z", &path, &mode);

	FileHandle *handle = new FileHandle{ nullptr };
	setPrivateData(self, handle, FileType);
	handle->path = path;
	handle->ops = SDL_IOFromFile(path, mode);
	if (!handle->ops){
		if (mode[0] == 'r' && !pathExists(path))
			raiseNoEntry(mrb, path);
		raiseIO(mrb, SDL_GetError());
	}
	return self;
}

static mrb_value fileRead(mrb_state *mrb, mrb_value self){
	mrb_value lengthObj = mrb_nil_value();
	mrb_get_args(mrb, "|o", &lengthObj);
	SDL_IOStream *ops = openStream(mrb, self);
	if (mrb_nil_p(lengthObj))
		return readStream(mrb, ops, -1);

	mrb_int length = mrb_integer(mrb_ensure_integer_type(mrb, lengthObj));
	mrb_value result = readStream(mrb, ops, length);
	if (length > 0 && RSTRING_LEN(result) == 0)
		return mrb_nil_value();
	return result;
}

static mrb_value fileGetByte(mrb_state *mrb, mrb_value self){
	Uint8 byte = 0;
	if (SDL_ReadIO(openStream(mrb, self), &byte, 1) != 1)
		return mrb_nil_value();
	return mrb_fixnum_value(byte);
}

static mrb_value fileInstanceWrite(mrb_state *mrb, mrb_value self){
	mrb_value *argv;
	mrb_int argc;
	mrb_get_args(mrb, "*", &argv, &argc);
	SDL_IOStream *ops = openStream(mrb, self);

	mrb_int written = 0;
	for (mrb_int i = 0; i < argc; ++i){
		mrb_value str = mrb_obj_as_string(mrb, argv[i]);
		size_t length = (size_t)RSTRING_LEN(str);
		if (SDL_WriteIO(ops, RSTRING_PTR(str), length) != length)
			raiseIO(mrb, SDL_GetError());
		written += (mrb_int)length;
	}
	return mrb_int_value(mrb, written);
}

static mrb_value fileAppend(mrb_state *mrb, mrb_value self){
	mrb_value value;
	mrb_get_args(mrb, "o", &value);
	mrb_value str = mrb_obj_as_string(mrb, value);
	size_t length = (size_t)RSTRING_LEN(str);
	if (SDL_WriteIO(openStream(mrb, self), RSTRING_PTR(str), length) != length)
		raiseIO(mrb, SDL_GetError());
	return self;
}

static mrb_value filePos(mrb_state *mrb, mrb_value self){
	return mrb_int_value(mrb, (mrb_int)SDL_TellIO(openStream(mrb, self)));
}

static mrb_value fileSeek(mrb_state *mrb, mrb_value self){
	mrb_int offset;
	mrb_int whence = SDL_IO_SEEK_SET;
	mrb_get_args(mrb, "i|i", &offset, &whence);
	if (SDL_SeekIO(openStream(mrb, self), offset, static_cast<SDL_IOWhence>(whence)) < 0)
		raiseIO(mrb, SDL_GetError());
	return mrb_fixnum_value(0);
}

static mrb_value fileClose(mrb_state *mrb, mrb_value self){
	FileHandle *handle = getPrivateData<FileHandle>(mrb, self, FileType);
	if (handle->ops){
		bool closed = SDL_CloseIO(handle->ops);
		handle->ops = nullptr;
		if (!closed)
			raiseIO(mrb, SDL_GetError());
	}
	return mrb_nil_value();
}

static mrb_value fileClosed(mrb_state *mrb, mrb_value self){
	return mrb_bool_value(!getPrivateData<FileHandle>(mrb, self, FileType)->ops);
}

static mrb_value modifyTime(mrb_state *mrb, const char *path){
	SDL_PathInfo info;
	if (SDL_GetPathInfo(path, &info))
		return timeFromSDL(mrb, info.modify_time);

	PHYSFS_Stat stat;
	if (PHYSFS_stat(path, &stat))
		return timeFromSDL(mrb, SDL_SECONDS_TO_NS(stat.modtime));

	raiseNoEntry(mrb, path);
	return mrb_nil_value();
}

static mrb_value fileMtime(mrb_state *mrb, mrb_value self){
	return modifyTime(mrb, getPrivateData<FileHandle>(mrb, self, FileType)->path.c_str());
}

static mrb_value fileClassMtime(mrb_state *mrb, mrb_value self){
	const char *path;
	mrb_get_args(mrb, "z", &path);
	return modifyTime(mrb, path);
}

static mrb_value fileClassRead(mrb_state *mrb, mrb_value self){
	const char *path;
	mrb_get_args(mrb, "z", &path);
	return readWholeFile(mrb, path);
}

static mrb_value fileClassWrite(mrb_state *mrb, mrb_value self){
	const char *path;
	mrb_value data;
	mrb_get_args(mrb, "zS", &path, &data);

	SDL_IOStream *ops = SDL_IOFromFile(path, "wb");
	if (!ops)
		raiseIO(mrb, SDL_GetError());

	size_t length = (size_t)RSTRING_LEN(data);
	size_t written = SDL_WriteIO(ops, RSTRING_PTR(data), length);
	if (!SDL_CloseIO(ops) || written != length)
		raiseIO(mrb, SDL_GetError());
	return mrb_int_value(mrb, (mrb_int)written);
}

static mrb_value fileExist(mrb_state *mrb, mrb_value self){
	const char *path;
	mrb_get_args(mrb, "z", &path);
	return mrb_bool_value(pathExists(path) || PHYSFS_exists(path));
}

static mrb_value fileIsFile(mrb_state *mrb, mrb_value self){
	const char *path;
	mrb_get_args(mrb, "z", &path);
	SDL_PathInfo info;
	return mrb_bool_value(SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE);
}

static mrb_value dirExist(mrb_state *mrb, mrb_value self){
	const char *path;
	mrb_get_args(mrb, "z", &path);
	SDL_PathInfo info;
	return mrb_bool_value(SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_DIRECTORY);
}

static mrb_value fileCopy(mrb_state *mrb, mrb_value self){
	const char *source, *destination;
	mrb_get_args(mrb, "zz", &source, &destination);
	if (!SDL_CopyFile(source, destination))
		raiseIO(mrb, SDL_GetError());
	return mrb_nil_value();
}

static mrb_value fileDelete(mrb_state *mrb, mrb_value self){
	const char *path;
	mrb_get_args(mrb, "z", &path);
	if (!pathExists(path))
		raiseNoEntry(mrb, path);
	if (!SDL_RemovePath(path))
		raiseIO(mrb, SDL_GetError());
	return mrb_fixnum_value(1);
}

static mrb_value fileRename(mrb_state *mrb, mrb_value self){
	const char *source, *destination;
	mrb_get_args(mrb, "zz", &source, &destination);
	if (!pathExists(source))
		raiseNoEntry(mrb, source);
	if (!SDL_RenamePath(source, destination))
		raiseIO(mrb, SDL_GetError());
	return mrb_fixnum_value(0);
}

static mrb_value fileChmod(mrb_state *mrb, mrb_value self){
	mrb_int mode;
	const char *path;
	mrb_get_args(mrb, "iz", &mode, &path);
	std::error_code error;
	std::filesystem::permissions(std::filesystem::u8path(path), static_cast<std::filesystem::perms>(mode), error);
	if (error)
		raiseIO(mrb, path);
	return mrb_fixnum_value(1);
}

static mrb_value fileSymlink(mrb_state *mrb, mrb_value self){
	const char *target, *link;
	mrb_get_args(mrb, "zz", &target, &link);
	std::error_code error;
	std::filesystem::create_symlink(std::filesystem::u8path(target), std::filesystem::u8path(link), error);
	if (error)
		raiseIO(mrb, link);
	return mrb_fixnum_value(0);
}

struct EntriesContext{
	mrb_state *mrb;
	mrb_value entries;
};

static SDL_EnumerationResult collectEntry(void *userdata, const char *dirname, const char *fname){
	EntriesContext *context = static_cast<EntriesContext*>(userdata);
	mrb_ary_push(context->mrb, context->entries, mrb_str_new_cstr(context->mrb, fname));
	return SDL_ENUM_CONTINUE;
}

static mrb_value dirEntries(mrb_state *mrb, mrb_value self){
	const char *path;
	mrb_get_args(mrb, "z", &path);
	EntriesContext context = { mrb, mrb_ary_new(mrb) };
	mrb_ary_push(mrb, context.entries, mrb_str_new_cstr(mrb, "."));
	mrb_ary_push(mrb, context.entries, mrb_str_new_cstr(mrb, ".."));
	if (!SDL_EnumerateDirectory(path, collectEntry, &context))
		raiseNoEntry(mrb, path);
	return context.entries;
}

static mrb_value dirMkdir(mrb_state *mrb, mrb_value self){
	const char *path;
	mrb_get_args(mrb, "z", &path);
	if (!SDL_CreateDirectory(path))
		raiseIO(mrb, SDL_GetError());
	return mrb_fixnum_value(0);
}

static mrb_value dirRmdir(mrb_state *mrb, mrb_value self){
	const char *path;
	mrb_get_args(mrb, "z", &path);
	std::error_code error;
	std::filesystem::path target = std::filesystem::u8path(path);
	if (!std::filesystem::is_directory(target, error) || !std::filesystem::remove(target, error) || error)
		raiseIO(mrb, path);
	return mrb_fixnum_value(0);
}

static mrb_value dirPwd(mrb_state *mrb, mrb_value self){
	char *current = SDL_GetCurrentDirectory();
	if (!current)
		raiseIO(mrb, SDL_GetError());
	std::string path = current;
	SDL_free(current);
	if (path.size() > 1 && (path.back() == '/' || path.back() == '\\'))
		path.pop_back();
	return mrb_str_new(mrb, path.data(), path.size());
}

void FileSystemBindingInit(mrb_state *mrb){
	struct RClass *file = defineDataClass(mrb, "File");
	struct RClass *fileTest = mrb_define_module(mrb, "FileTest");
	struct RClass *dir = mrb_define_module(mrb, "Dir");

	mrb_define_method(mrb, file, "initialize", fileInitialize, MRB_ARGS_ARG(1, 1));
	mrb_define_method(mrb, file, "read", fileRead, MRB_ARGS_OPT(1));
	mrb_define_method(mrb, file, "getbyte", fileGetByte, MRB_ARGS_NONE());
	mrb_define_method(mrb, file, "write", fileInstanceWrite, MRB_ARGS_ANY());
	mrb_define_method(mrb, file, "<<", fileAppend, MRB_ARGS_REQ(1));
	mrb_define_method(mrb, file, "pos", filePos, MRB_ARGS_NONE());
	mrb_define_method(mrb, file, "seek", fileSeek, MRB_ARGS_ARG(1, 1));
	mrb_define_method(mrb, file, "close", fileClose, MRB_ARGS_NONE());
	mrb_define_method(mrb, file, "closed?", fileClosed, MRB_ARGS_NONE());
	mrb_define_method(mrb, file, "mtime", fileMtime, MRB_ARGS_NONE());
	mrb_define_class_method(mrb, file, "mtime", fileClassMtime, MRB_ARGS_REQ(1));

	mrb_define_class_method(mrb, file, "read", fileClassRead, MRB_ARGS_REQ(1));
	mrb_define_class_method(mrb, file, "write", fileClassWrite, MRB_ARGS_REQ(2));
	mrb_define_class_method(mrb, file, "exist?", fileExist, MRB_ARGS_REQ(1));
	mrb_define_class_method(mrb, file, "file?", fileIsFile, MRB_ARGS_REQ(1));
	mrb_define_class_method(mrb, file, "directory?", dirExist, MRB_ARGS_REQ(1));
	mrb_define_class_method(mrb, file, "copy", fileCopy, MRB_ARGS_REQ(2));
	mrb_define_class_method(mrb, file, "delete", fileDelete, MRB_ARGS_REQ(1));
	mrb_define_class_method(mrb, file, "rename", fileRename, MRB_ARGS_REQ(2));
	mrb_define_class_method(mrb, file, "chmod", fileChmod, MRB_ARGS_REQ(2));
	mrb_define_class_method(mrb, file, "symlink", fileSymlink, MRB_ARGS_REQ(2));

	mrb_define_module_function(mrb, fileTest, "exist?", fileExist, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, fileTest, "file?", fileIsFile, MRB_ARGS_REQ(1));

	mrb_define_module_function(mrb, dir, "entries", dirEntries, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, dir, "mkdir", dirMkdir, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, dir, "rmdir", dirRmdir, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, dir, "exist?", dirExist, MRB_ARGS_REQ(1));
	mrb_define_module_function(mrb, dir, "pwd", dirPwd, MRB_ARGS_NONE());
}
