#pragma once
#ifndef DEFAULT_RENDER_BACKEND
	#define DEFAULT_RENDER_BACKEND "simple"
#endif
#include <SDL3/SDL_platform_defines.h>
#include <SDL3/SDL_stdinc.h>
#include <string>
#include <vector>

struct Config {
	std::string renderer = DEFAULT_RENDER_BACKEND;
	std::string ModsDirPath = "mods";
	Uint32 TexPool_maxMemSize = 20000000;
	const char* windowTitle = "Oneshot: Sunshine";
	char* scripts = "Data/xScripts.rxdata";
	char* journal_address = "127.0.0.1";

	#ifdef SDL_PLATFORM_VITA
		char* DataPath = "ux0:/data/Sunshine";
		char* gameFolder = "ux0:/data/Sunshine";
	#elif SDL_PLATFORM_PS2
		char* DataPath = "mc0:/";
		char* gameFolder = "mc0:/";    
	#elif SDL_PLATFORM_EMSCRIPTEN
		char* DataPath = nullptr;
		char* gameFolder = "/";
	#else
		char* DataPath = nullptr;
		char* gameFolder = nullptr;
	#endif

	int journal_port = 23821;
	int journal_timeout = 500;
    #ifdef SDL_PLATFORM_VITA
		int defScreenW = 960;
		int defScreenH = 544;
	#elif SDL_PLATFORM_PS2
		int defScreenW = 640;
		int defScreenH = 448;
	#elif SDL_PLATFORM_DOS
		int defScreenW = 640;
		int defScreenH = 480;		
	#else
    	int defScreenW = 640;
    	int defScreenH = 480;
    #endif
    

    bool renderStats : 1 = false;
    bool subImageFix : 1 = false;
    bool enableBlitting : 1 = true;
    bool pathCache : 1 = true;
    bool debugMode : 1 = false;
    bool fixedAspectRatio : 1 = true;
    bool smoothScaling : 1 = false;
    #ifdef SDL_PLATFORM_VITA
		bool resolutionOverridden : 1 = true;
	#elif SDL_PLATFORM_PS2
		bool resolutionOverridden : 1 = true;
	#elif SDL_PLATFORM_DOS
		bool resolutionOverridden : 1 = true;
	#else
		bool resolutionOverridden : 1 = false;
    #endif
    void read(int argc, char* argv[]);
};

extern Config conf;
