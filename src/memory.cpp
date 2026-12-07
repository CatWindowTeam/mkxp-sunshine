#include <physfs.h>
#include <SDL3/SDL_stdinc.h>

static void* physfsMalloc(PHYSFS_uint64 size){
    return SDL_malloc((size_t)size);
}

static void* physfsRealloc(void* ptr, PHYSFS_uint64 size){
    return SDL_realloc(ptr, (size_t)size);
}

static PHYSFS_Allocator physfs_allocator = {
    nullptr,
    nullptr,
    physfsMalloc,
    physfsRealloc,
    SDL_free
};

void initMemoryFunctions(){
	PHYSFS_setAllocator(&physfs_allocator);
}
