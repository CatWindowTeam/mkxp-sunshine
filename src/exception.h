#pragma once
#include <string>
#include <sstream>
#include <iostream>
#include "meow.h"
#ifdef SUNSHINE_COLORED_TERMINAL_OUTPUT
	#include "rang.hpp"
#endif

struct Exception : std::exception{
	std::string msg;	

	template<typename... Args>
	Exception(Args&&... args) noexcept {
		std::ostringstream buf;
		(buf << ... << args);
		msg = buf.str();
		
		#ifdef SUNSHINE_COLORED_TERMINAL_OUTPUT
			std::cout << rang::fgB::red << "[EXCEPTION] " << msg << rang::fg::reset << "\n";
		#else
    		std::cout << "[EXCEPTION] " << msg << "\n";
    	#endif
    	//TODO: fix it
    	//logs.push_back(msg);
	}

	const char* what() const noexcept override {
	    return msg.c_str();
	}
};
