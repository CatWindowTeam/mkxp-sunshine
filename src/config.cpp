#include <SDL3/SDL_platform_defines.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_filesystem.h>
#include "config.h"
#include "logger.h"

Config conf;

static bool is_bool(const char *arg){
	if(SDL_strcmp(arg, "true") == 0){
		return true;
	}else{
		return false;
	}
}

static bool is_next_arg_exists(const char *arg){
	if(arg == nullptr){
		Error_Log("Command line arguments parsing error: not enough arguments");
		return false;
	}else{
		return true;
	}
}

void Config::read(int argc, char* argv[]){
	unsigned int next_arg = 0;
	for(int i = 1; i < argc; i++){
		//просчитываем заранее что-бы уменьшить кол вол математических операций
		next_arg = i + 1;

		if(SDL_strcmp(argv[i], "--help") == 0){
			std::cout <<
				"\n--debug - debug mode\n"
				"--fixedAspectRatio (true/false) - fixed aspect ratio(default: true)\n"
				"--width (integer) - window width\n"
				"--height (integer) - window height\n"
				"--syncToRefreshrate (true/false) - Use a fixed framerate that is approx. equal to the"
													"native screen refresh rate. This is different from "
													"'fixedFramerate' because the actual frame rate is "
													"reported back to the game, ensuring correct timers."
													"If the screen refresh rate cannot be determined, this option is force-disabled\n"
				"--subImageFix (true/false) - Work around buggy graphics drivers which don't properly synchronize texture access, " 
													"most apparent when text doesn't show up or the map tileset doesn't render at all\n"
				"--enableBlitting (true/false) - framebuffer blitting if the driver is capable of it. Some drivers carry buggy implementations of this functionality"
													", so disabling it can be used as a workaround\n"
				"--pathCache (true/false) - Index all accesible assets via their lower case path (emulates windows case insensitivity)\n"
				"--renderStats - Print render statistics once per second\n"
				"--JournalPort (integer) - journal port\n)"
				"--JournalTimeout (integer) - journal timeout\n"
				"--JournalAddress (network address) - journal network address\n"
				"--TexPool_MaxMem (integer) - TexPool max memory size\n"
				"--ModsDir (path) - path to mods directory\n"
				"--gamescripts (path) - path to scripts file\n"
				//TODO: use DEFAULT_RENDER_BACKEND
				"--renderer (name) - render backend(default: gl-mkxp)\n"
				"--gamefolder (path) - game directory(default: empty)\n\n"
			;
		}
		else if(SDL_strcmp(argv[i], "--debug") == 0){
			debugMode = true;
		}
		else if(SDL_strcmp(argv[i], "--fixedAspectRatio") == 0){
			if(is_next_arg_exists(argv[next_arg])){
				fixedAspectRatio = is_bool(argv[next_arg]);	
			}
		}
		else if(SDL_strcmp(argv[i], "--syncToRefreshrate") == 0){
			if(is_next_arg_exists(argv[next_arg])){
				syncToRefreshrate = is_bool(argv[next_arg]);
			}
		}
		else if(SDL_strcmp(argv[i], "--subImageFix") == 0){
			if(is_next_arg_exists(argv[next_arg])){
				subImageFix = is_bool(argv[next_arg]);
			}
		}
		else if(SDL_strcmp(argv[i], "--enableBlitting") == 0){
			if(is_next_arg_exists(argv[next_arg])){
				enableBlitting = is_bool(argv[next_arg]);
			}
		}
		else if(SDL_strcmp(argv[i], "--pathCache") == 0){
			if(is_next_arg_exists(argv[next_arg])){
				pathCache = is_bool(argv[next_arg]);
			}
		}
		else if(SDL_strcmp(argv[i], "--renderStats") == 0){
			renderStats = true;
		}
		else if(SDL_strcmp(argv[i], "--ModsDir") == 0){
			if(is_next_arg_exists(argv[next_arg])){
				ModsDirPath = std::string(argv[i + 1]);
			}
		}
		else if(SDL_strcmp(argv[i], "--gamescripts") == 0){
			if(is_next_arg_exists(argv[next_arg])){
				scripts = argv[next_arg];
			}
		}
		else if(SDL_strcmp(argv[i], "--JournalAddress") == 0){
			if(is_next_arg_exists(argv[next_arg])){
				journal_address = argv[next_arg];
			}
		}
		else if(SDL_strcmp(argv[i], "--gamefolder") == 0){
			if(is_next_arg_exists(argv[next_arg])){
				gameFolder = argv[next_arg];
			}
		}
		else if(SDL_strcmp(argv[i], "--renderer") == 0){
			if(is_next_arg_exists(argv[next_arg])){
				renderer = std::string(argv[next_arg]);
			}
		}
		else if(SDL_strcmp(argv[i], "--width") == 0){
			if(is_next_arg_exists(argv[next_arg])){
				if(SDL_sscanf(argv[next_arg], "%i", &defScreenW) != 1){
					Error_Log("Failed to parse command line arguments. ", argv[next_arg], " not an integer");
			    	std::exit(1);
				}
				resolutionOverridden = true;
			}
		}
		else if(SDL_strcmp(argv[i], "--height") == 0){
			if(is_next_arg_exists(argv[next_arg])){
				if(SDL_sscanf(argv[next_arg], "%i", &defScreenH) != 1){
					Error_Log("Failed to parse command line arguments. ", argv[next_arg], " not an integer");
			    	std::exit(1);
				}
				resolutionOverridden = true;
			}
		}
		else if(SDL_strcmp(argv[i], "--JournalPort") == 0){
			if(is_next_arg_exists(argv[next_arg])){
				if(SDL_sscanf(argv[next_arg], "%i", &journal_port) != 1){
					Error_Log("Failed to parse command line arguments. ", argv[next_arg], " not an integer");
			    	std::exit(1);
				}
			}
		}
		else if(SDL_strcmp(argv[i], "--JournalTimeout") == 0){
			if(is_next_arg_exists(argv[next_arg])){
				if(SDL_sscanf(argv[next_arg], "%i", &journal_timeout) != 1){
					Error_Log("Failed to parse command line arguments. ", argv[next_arg], " not an integer");
			    	std::exit(1);
				}
			}
		}
		else if(SDL_strcmp(argv[i], "--TexPool_MaxMem") == 0){
			if(is_next_arg_exists(argv[next_arg])){
				if(SDL_sscanf(argv[next_arg], "%i", &TexPool_maxMemSize) != 1){
					Error_Log("Failed to parse command line arguments. ", argv[next_arg], " not an integer");
			    	std::exit(1);
			    }
			}
		}
    }

    #ifdef defined(SDL_PLATFORM_ANDROID) && !defined(TERMUX)
    	commonDataPath = SDL_GetAndroidInternalStoragePath();
    	gameFolder = SDL_GetAndroidExternalStoragePath();
    #else
    	char* PrefPath = SDL_GetPrefPath("CatWindowTeam", "Sunshine");
    	if(!PrefPath){
    		Meow::MessageBox_warning("Failed to get app data path");
    		std::exit(1);
    	}

    	commonDataPath = PrefPath;
    	SDL_free(PrefPath);
    #endif
}
