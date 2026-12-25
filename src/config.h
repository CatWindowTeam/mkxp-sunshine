#pragma once
#ifndef DEFAULT_RENDER_BACKEND
	#define DEFAULT_RENDER_BACKEND "simple"
#endif
#include <SDL3/SDL_platform_defines.h>
#include <SDL3/SDL_stdinc.h>
#include <string>
#include <vector>

struct Config {
    bool debugMode = false;
    bool fixedAspectRatio = true;
    bool smoothScaling = false;

    #ifdef SDL_PLATFORM_VITA
		bool resolutionOverridden = true;
		int defScreenW = 960;
		int defScreenH = 544;
	#elif SDL_PLATFORM_PS2
		bool resolutionOverridden = true;
		int defScreenW = 640;
		int defScreenH = 448;		
	#elif SDL_PLATFORM_DOS
		bool resolutionOverridden = true;
		int defScreenW = 640;
		int defScreenH = 480;		
	#else
		bool resolutionOverridden = false;
    	int defScreenW = 640;
    	int defScreenH = 480;
    #endif
    const char* windowTitle = "Oneshot: Sunshine";

    bool syncToRefreshrate = false;
    std::string renderer = DEFAULT_RENDER_BACKEND;
    bool renderStats = false;
    bool subImageFix = false;
    bool enableBlitting = true;
    #ifdef SDL_PLATFORM_DOS
    	bool pathCache = false;
    #else
    	bool pathCache = true;	
    #endif
    std::string journal_address = "127.0.0.1";
    int journal_port = 23821;
	int journal_timeout = 500;
	Uint32 TexPool_maxMemSize = 20000000;

    struct {
        std::string ModsDirPath = "mods";
        bool skip_modloader_screen = false;
    } Modloader;

    bool useScriptNames = false;

    std::vector<std::string> fontSubs;

    struct {
    	#ifdef SDL_PLATFORM_DOS
			std::string scripts = "Data/xScripts.rxd";
		#else
        	std::string scripts = "Data/xScripts.rxdata";
        #endif
    } game;

    #ifdef SDL_PLATFORM_VITA
    	std::string customDataPath;
    	std::string commonDataPath = "ux0:/data/Sunshine";
    	std::string gameFolder = "ux0:/data/Sunshine";
    #elif SDL_PLATFORM_PS2
    	std::string customDataPath;
    	std::string commonDataPath = "mc0:/";
    	std::string gameFolder = "mc0:/";    
    #elif SDL_PLATFORM_EMSCRIPTEN
    	std::string customDataPath;
    	std::string commonDataPath;
    	std::string gameFolder = "/";
    #else
    	std::string customDataPath;
    	std::string commonDataPath;
    	std::string gameFolder = ".";
    #endif
    void read(int argc, char* argv[]);
};

extern Config conf;
