// Functions for mobile or portable devices support
#include "portable.h"
#include "meow.h"
#include <SDL3/SDL_platform_defines.h>
#include <physfs.h>

void mount_assets_archive(){
	#ifdef SDL_PLATFORM_VITA
		if(!PHYSFS_mount("app0:assets.zip", nullptr, 0)) {
		    Meow::MessageBox_warning("Failed to mount assets archive: %s", PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode()));
		}
	#elif SDL_PLATFORM_ANDROID
		if(!PHYSFS_mount("assets://assets.zip", nullptr, 0)) {
			Meow::MessageBox_warning("Failed to mount assets archive: %s", PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode()));
		}
	#endif
}
