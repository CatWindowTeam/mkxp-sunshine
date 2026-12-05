#ifdef SUNSHINE_PROFILER
	#include <SDL3/SDL_thread.h>
	#include <SDL3/SDL_stdinc.h>
	#include "sharedstate.h"
	#include "eventthread.h"
	#include "logger.h"
	
	int profiler_thread(void* data){
		RGSSThreadData *threadData = static_cast<RGSSThreadData *>(data);
		while(!threadData->rqTerm){
			Log("SDL_malloc's: ", SDL_GetNumAllocations());
			SDL_Delay(300);
		}
	    return(0);
	}
#endif
