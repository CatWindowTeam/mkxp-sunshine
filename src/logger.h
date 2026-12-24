#pragma once
#include <iostream>
#include <sstream>
#include <utility>
#include <vector>
#include "meow.h"
#include <SDL3/SDL_platform_defines.h>
#ifdef SDL_PLATFORM_EMSCRIPTEN
	#include <emscripten/console.h>
#elif SDL_PLATFORM_DOS
	#include <fcntl.h>
	#include <io.h>
	#include <stdio.h>
	#include <string.h>
	#include <unistd.h>
#endif
#ifdef SUNSHINE_COLORED_TERMINAL_OUTPUT
	#include "rang.hpp"
#endif

#ifdef SDL_PLATFORM_DOS
	inline int write_to_serial(const char* msg){
	    int fd = open("COM1", O_WRONLY | O_BINARY);
		if(fd < 0) {
			return 1;
		}

		int len = (int)strlen(msg);
		if(write(fd, msg, len) != len) {
			close(fd);
			return 1;
		}

		close(fd);
		return 0;
	}
#endif

template<typename... Args>
void Debug_Log(Args&&... args){
	#ifndef NDEBUG
		std::ostringstream buf;
		buf << "[DBG] ";
	    (buf << ... << args) << '\n';
    	auto message = buf.str();
		#ifdef SDL_PLATFORM_EMSCRIPTEN
			emscripten_console_log(message.c_str());
		#else
    		#ifdef SUNSHINE_COLORED_TERMINAL_OUTPUT
    			std::cout << rang::fgB::cyan << message << rang::fg::reset;
    		#else
    			std::cout << message;
    		#endif
    	#endif
    	#ifdef SDL_PLATFORM_DOS
    		write_to_serial(message.c_str());
    	#endif
    	logs.push_back(std::move(message));
    #endif
}

template<typename... Args>
void Log(Args&&... args){
	std::ostringstream buf;
	buf << "[INF] ";
    (buf << ... << args) << '\n';
    auto message = buf.str();

	#ifdef SDL_PLATFORM_EMSCRIPTEN
		emscripten_console_log(message.c_str());
	#else
		std::cout << message;
	#endif
	#ifdef SDL_PLATFORM_DOS
		write_to_serial(message.c_str());
	#endif
    logs.push_back(std::move(message));
}

template<typename... Args>
void Warn_Log(Args&&... args){
	std::ostringstream buf;
	buf << "[WRN] ";
	
    (buf << ... << args) << '\n';
    auto message = buf.str();

	#ifdef SDL_PLATFORM_EMSCRIPTEN
		emscripten_console_warn(message.c_str());
	#else
		#ifdef SUNSHINE_COLORED_TERMINAL_OUTPUT
			std::cout << rang::fgB::yellow << message << rang::fg::reset;
		#else
    		std::cout << message;
    	#endif
    #endif
    #ifdef SDL_PLATFORM_DOS
    	write_to_serial(message.c_str());
    #endif
    logs.push_back(std::move(message));
}

template<typename... Args>
void Error_Log(Args&&... args){
	std::ostringstream buf;
	buf << "[ERR] ";
	
    (buf << ... << args) << '\n';
    auto message = buf.str();
    
	#ifdef SDL_PLATFORM_EMSCRIPTEN
		emscripten_console_error(message.c_str());
	#else
		#ifdef SUNSHINE_COLORED_TERMINAL_OUTPUT
			std::cout << rang::fgB::red << message << rang::fg::reset;
		#else
    		std::cout << message;
    	#endif
    #endif
    #ifdef SDL_PLATFORM_DOS
    	write_to_serial(message.c_str());
    #endif
    logs.push_back(std::move(message));
}
