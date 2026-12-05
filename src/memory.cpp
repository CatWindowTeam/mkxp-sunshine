#include <physfs.h>
#include <SDL3/SDL_stdinc.h>
//в пизду я ебал на английском писать, карчое принуждаем тут все библиотеки юзать SDL_malloc потому что он гарантирует очистку всех ресурсов при выходе а ещё что бы
//всё было +- стандартизировано и работало вместе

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
