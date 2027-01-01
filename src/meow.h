#pragma once
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_messagebox.h>
#include <sstream>
#include <vector>
#include <string>

#define STRINGIFY_IMPL(x) #x
#define STRINGIFY(x) STRINGIFY_IMPL(x)
#ifndef VERSION_STRING
    #define VERSION_STRING "Unknown"
#endif

inline std::vector<std::string> logs = {};

namespace Meow{
	inline bool show_crash_screen = false;
	void crash_screen(SDL_Window* win, const char* crash_message);

	template<typename... Args>
	inline void MessageBox_warning(Args&&... args){
		std::ostringstream buf;
		(buf << ... << args);
		std::string message = buf.str();

    	SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING, "Warning", message.c_str(), NULL);
    	logs.push_back(std::move(message));
	}
}

// while(false){} for avoiding error when we use this macros in "if else"
#ifdef SUNSHINE_UNSAFE_OPTIMIZATIONS
	#define NULL_CHECK(var) if(var == nullptr)[[unlikely]]{ \
	    throw std::runtime_error("NULL check triggered in " __FILE__); \
	} while(false){}
#else
	#define NULL_CHECK(var) if(var == nullptr)[[unlikely]]{ \
	    throw std::runtime_error("NULL check triggered at " __FILE__ ":" STRINGIFY(__LINE__)); \
	} while(false){}
#endif


#ifdef __cplusplus
	#ifdef defined(__clang__) || defined(__GNUC__)
		#define RESTRICT __restrict__
	#elif _MSC_VER
		#define RESTRICT __restrict
	#else
		#define RESTRICT
	#endif 
#else
	#define RESTRICT restrict
#endif
