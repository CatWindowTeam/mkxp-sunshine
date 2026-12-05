//custom memory functions for mruby
#include <SDL3/SDL_stdinc.h>

void* mrb_basic_alloc_func(void *p, size_t size){
	if(size == 0){
		SDL_free(p);
  		return NULL;
  	}else{
  		return SDL_realloc(p, size);
  }
}
