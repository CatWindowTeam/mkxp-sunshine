#pragma once
#include <string>
#include <sstream>

struct Exception : std::exception{
	std::string msg;	

	template<typename... Args>
	Exception(Args&&... args) noexcept {
		std::ostringstream buf;
		(buf << ... << args);
		msg = buf.str();
	}

	const char* what() const noexcept override {
	    return msg.c_str();
	}
};
