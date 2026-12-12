#pragma once
#define STRINGIFY_IMPL(x) #x
#define STRINGIFY(x) STRINGIFY_IMPL(x)
#include "exception.h"
#include <SDL3/SDL_video.h>
#include <vector>
#include <string>
inline std::vector<std::string> logs = {};

// bcz vs code dropping fake errors
#ifndef VERSION_STRING
    #define VERSION_STRING "Unknown"
#endif

inline bool show_crash_screen = false;
void WarnMsg(const char *fmt, ...);
void crash_screen(SDL_Window* win, const char* crash_message);


// while(false){} for avoiding error when we use this macros in "if else"
#ifdef SUNSHINE_UNSAFE_OPTIMIZATIONS
	#define NULL_CHECK(var) if(var == nullptr)[[unlikely]]{ \
	    throw std::runtime_error("NULL check triggered in " __FILE__); \
	} while(false){}
#else
	#define NULL_CHECK(var) if(var == nullptr)[[unlikely]]{ \
	    throw std::runtime_error("NULL check triggered at " __FILE__ ":" + STRINGIFY(__LINE__)); \
	} while(false){}
#endif
