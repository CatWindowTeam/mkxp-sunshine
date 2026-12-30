/*
** main.cpp
**
** This file is part of mkxp.
**
** Copyright (C) 2013 Jonas Kulla <Nyocurio@gmail.com>
**
** mkxp is free software: you can redistribute it and/or modify
** it under the terms of the GNU General Public License as published by
** the Free Software Foundation, either version 2 of the License, or
** (at your option) any later version.
**
** mkxp is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
** GNU General Public License for more details.
**
** You should have received a copy of the GNU General Public License
** along with mkxp.  If not, see <http://www.gnu.org/licenses/>.
*/

#include <SDL3/SDL.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_system.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_platform_defines.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <physfs.h>
#include <unistd.h>
#include <chrono>
#include <filesystem>
#include <exception>
#include <fstream>
#include <memory>
#include <string>
#ifdef SDL_PLATFORM_WINDOWS
	#include <windows.h>
#endif
#include "binding.h"
#include "logger.h"
#include "eventthread.h"
#include "exception.h"
#include "meow.h"
#include "portable.h"
#include "sharedstate.h"
#include "sunshine.h"
#include "memory.h"
#include "icon.png.xxd"
#include "gamecontrollerdb.txt.xxd"
// avoid LSP server errors
#ifndef VERSION_STRING
	#define VERSION_STRING "Unknown"
#endif

static int rgssThreadFun(void *userdata){
	RGSSThreadData *threadData = static_cast<RGSSThreadData *>(userdata);
	try{
		SDL_Window *win = threadData->window;
		std::unique_ptr<IRenderContext> renderContext;
		renderContext.reset(createRenderContext(win, conf.renderer));
		SharedState::initInstance(threadData);

		/* Start script execution */
		scriptBinding->execute();
		threadData->rqTermAck.set();
		threadData->ethread->requestTerminate();
		SharedState::finiInstance();
	}catch(const Exception &e){
		threadData->rgssErrorMsg = e.msg;
		threadData->ethread->requestTerminate();
		threadData->rqTermAck.set();
		return 0;
	}
	return 0;
}

int main(int argc, char *argv[]){
	#ifdef TERMUX
		SDL_SetMainReady();
	#endif

	// - why...?
	// - meow
	std::cin.tie(nullptr);

	//src/memory.cpp
	initMemoryFunctions();

	//src/config,cpp
  	conf.read(argc, argv);

	#ifdef SDL_PLATFORM_WINDOWS
		if(conf.debugMode == true){
	    		AllocConsole();
	    		freopen("CONOUT$", "w", stdout);
	    		freopen("CONOUT$", "w", stderr);
		}
	#endif

	//fuck memory safity i need more SPEEEEEEEEEEEEEEEEEEEEEEEEEEED
  	SDL_SetHint("SDL_HINT_INVALID_PARAM_CHECKS", "1");

  	startTime = std::chrono::high_resolution_clock::now();
 	SDL_SetHint("SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS", "0");
 	SDL_SetAppMetadata("Oneshot: Sunshine", VERSION_STRING, "meow.catwindowteam.sunshine");
 	#ifdef SDL_PLATFORM_DOS
   		SDL_SetHint("SDL_HINT_DOS_ALLOW_DIRECT_FRAMEBUFFER", "1");
	#elif SDL_PLATFORM_UNIX
  		SDL_SetHint("SDL_HINT_VIDEO_X11_NET_WM_BYPASS_COMPOSITOR", "0");
  		SDL_SetHint("SDL_HINT_VIDEO_X11_ENABLE_XSYNC_EXT", "1");
	#elif SDL_PLATFORM_WINDOWS
  		SDL_SetHint("SDL_HINT_WINDOWS_RAW_KEYBOARD", "1");
  		SDL_SetHint("SDL_HINT_WINDOWS_RAW_KEYBOARD_EXCLUDE_HOTKEYS", "1");
	#elif SDL_PLATFORM_ANDROID
  		SDL_SetHint("SDL_HINT_ANDROID_ALLOW_PERSISTENT_FOLDER_ACCESS", "1");
  		SDL_SetHint("SDL_HINT_TOUCH_MOUSE_EVENTS", "1");
  		SDL_SetHint("SDL_HINT_MOUSE_TOUCH_EVENTS", "1");
	#endif
	#ifdef __gnu_hurd__
		SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
		SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
		SDL_SetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0");
	#endif

	/* initialize SDL first */
	if(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_GAMEPAD) == false)[[unlikely]]{
    	Meow::MessageBox_warning(SDL_GetError());
    	return 1;
  	}

  	if(TTF_Init() == false)[[unlikely]]{
		Meow::MessageBox_warning(SDL_GetError());
    	SDL_Quit();
    	return 1;
  	}

  	if(MIX_Init() == false)[[unlikely]]{
    	Meow::MessageBox_warning(SDL_GetError());
    	TTF_Quit();
    	SDL_Quit();
    	return 1;
  	}

	#ifdef SDL_PLATFORM_DOS
   		SDL_SetHint("SDL_HINT_DOS_ALLOW_DIRECT_FRAMEBUFFER", "1");
	#endif
	SDL_GL_ResetAttributes();

	// Setup render backend selected by config
	setupRenderWindowAttributes(conf.renderer);
    SDL_Window *win = SDL_CreateWindow(conf.windowTitle, conf.defScreenW, conf.defScreenH, renderWindowFlags(conf.renderer) | SDL_WINDOW_INPUT_FOCUS | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if(!win)[[unlikely]]{
    	Meow::MessageBox_warning(SDL_GetError());
    	MIX_Quit();
    	TTF_Quit();
    	SDL_Quit();
    	return 1;
    }
    
    if(probeRenderBackend(win, conf.renderer)){
		Log("Render backend: ", conf.renderer);
    }else{
		Warn_Log("Render backend unavailable: ", conf.renderer, " - ", SDL_GetError());
		SDL_DestroyWindow(win);
		return 1;
    }

	try{
  		if(!EventThread::allocUserEvents())[[unlikely]]{
    		throw Exception("Error allocating SDL user events");
  		}

		if(conf.gameFolder != nullptr){
    		if(chdir(conf.gameFolder) != 0)[[unlikely]]{
      			throw Exception("Unable to switch into game folder ", conf.gameFolder);
    		}
		}else{
			char *gameRoot = SDL_GetCurrentDirectory();
			if(!gameRoot) throw Exception(SDL_GetError());
			conf.gameFolder = gameRoot;
			SDL_free(gameRoot);
		}

		/* Initialize physfs here so that config can call PHYSFS_getPrefDir */
		#ifdef SDL_PLATFORM_ANDROID
			PHYSFS_AndroidInit androidInit;
	  		androidInit.jnienv = SDL_GetAndroidJNIEnv();
	  		androidInit.context = SDL_GetAndroidActivity();
	  		PHYSFS_init((const char *)&androidInit);
		#else
	  		PHYSFS_init(argc > 0 ? argv[0] : "oneshot");
		#endif

		//mount current dir for PhysFS
		char *gameRoot = SDL_GetCurrentDirectory();
		if(!gameRoot){
		    throw Exception(SDL_GetError());
		}
		
		if (!PHYSFS_mount(gameRoot, nullptr, 1)) {
		    Log("PHYSFS_mount failed: ", PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode()));
		    SDL_free(gameRoot);
		    throw Exception("Unable to mount game folder");
		}
		SDL_free(gameRoot);

		// Modloader!
		#ifdef SUNSHINE_MODLOADER
			if(std::filesystem::exists(conf.ModsDirPath) && std::filesystem::is_directory(conf.ModsDirPath)){
				for(const auto &entry : std::filesystem::directory_iterator(conf.ModsDirPath, std::filesystem::directory_options::skip_permission_denied)) {
					auto &p = entry.path();
					if(!std::filesystem::is_regular_file(p)) continue;

					auto ext = p.extension().string();
					std::string full = p.string();
					
					if(ext == ".zip"){
						if(!PHYSFS_mount(full.c_str(), "", 1)){
							Error_Log("Failed to load ", full, ", error: ", PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode()));
						}else{
							Log("Loaded mod ", full);
						}
					}
				}
			}
		#endif

		/* OSX and Windows have their own native ways of
		 * dealing with icons; don't interfere with them */
		#ifdef SDL_PLATFORM_UNIX
			SDL_IOStream *iconSrc;
	    	iconSrc = SDL_IOFromConstMem(assets_icon_png, assets_icon_png_len);
  			SDL_Surface *iconImg = IMG_Load_IO(iconSrc, true);
  			SDL_SetWindowIcon(win, iconImg);
  			SDL_DestroySurface(iconImg);
		#endif

		// TODO: rewrite this shit
		#ifndef SUNSHINE_JOURNAL_DISABLE
			char *current_directory = SDL_GetCurrentDirectory();
			unsigned int path_len = SDL_strlen(conf.DataPath) + 10;
			char* path = (char*)SDL_malloc(path_len);
			
			#ifdef SDL_PLATFORM_WINDOWS
				SDL_snprintf(path, path_len, "%s\\journal", conf.DataPath);
			#else
				SDL_snprintf(path, path_len, "%s/journal", conf.DataPath);
			#endif
			
			FILE* file = fopen(path, "w");
			if(file == nullptr){
				Warn_Log("Failed to open ", path);
			}else{
				if(conf.gameFolder == nullptr){
					fputs(SDL_GetCurrentDirectory(), file);	
				}else{
					fputs(conf.gameFolder, file);	
				}
				fclose(file);
			}
			
			SDL_free(path);
			SDL_free(current_directory);
		#endif
		
  		SDL_AudioSpec spec{};
  		spec.format = SDL_AUDIO_F32;
  		spec.channels = 2;
  		spec.freq = 44100;

  		MIX_Mixer *mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec);
  		if(!mixer)[[unlikely]]{
    		throw Exception("Error creating Mixer Device, check your system audio configuration");
		}

		EventThread eventThread;

		float refreshRate = 60.0f;
		SDL_DisplayID displayID = SDL_GetDisplayForWindow(win);

		const SDL_DisplayMode *mode = SDL_GetCurrentDisplayMode(displayID);
		if(mode != nullptr && mode->refresh_rate > 0.0f)
    		refreshRate = mode->refresh_rate;

  		RGSSThreadData rtData(&eventThread, win, mixer, refreshRate);

		#ifndef defined(SDL_PLATFORM_DOS) || defined(SDL_PLATFORM_PS2)
			/* Add controller bindings from embedded controller DB */
			SDL_AddGamepadMappingsFromIO(SDL_IOFromConstMem(gamecontrollerdb, gamecontrollerdb_len), true);
		#endif
		
  		int winW, winH;
  		SDL_GetWindowSize(win, &winW, &winH);
  		rtData.windowSizeMsg.post(Vec2i(winW, winH));

  		// Mount embeded in APK or VPK file assets archive, on Desktop don't do
  		// anyfing
  		mount_assets_archive();

  		/* Load and post key bindings */
  		rtData.bindingUpdateMsg.post(loadBindings());

  		/* Start RGSS thread */
  		SDL_Thread *rgssThread = SDL_CreateThread(rgssThreadFun, "rgss", &rtData);

  		/* Start event processing */
  		eventThread.process(rtData);
  		/* Request RGSS thread to stop */
  		rtData.rqTerm.set();

  		/* Wait for RGSS thread response */
  		for(int i = 0; i < 1000; ++i) {
    		/* We can stop waiting when the request was ack'd */
    		if (rtData.rqTermAck) {
      			Log("RGSS thread ack'd request after ", i * 10, "ms");
      			break;
    		}
    		/* Give RGSS thread some time to respond */
    		SDL_Delay(10);
 	 	}

  		/* If RGSS thread ack'd request, wait for it to shutdown,
  		 * otherwise abandon hope and just end the process as is. */
  		if (rtData.rqTermAck){
   			SDL_WaitThread(rgssThread, 0);
  		}else{
    		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, conf.windowTitle, "The scripts interpritator seems to be stuck and Sunshine will now force quit", win);
  		}
		
  		if(!rtData.rgssErrorMsg.empty()) {
    		throw Exception(rtData.rgssErrorMsg);
  		}

  		/* Clean up any remainin events */
  		eventThread.cleanup();
  		MIX_DestroyMixer(mixer);
  		PHYSFS_deinit();
  	}catch(std::exception &e){
  		Warn_Log("Fatal error: ", e.what());
  		Meow::crash_screen(win, e.what());
  	}
  	
  	SDL_DestroyWindow(win);
  	MIX_Quit();
  	TTF_Quit();
  	SDL_Quit();
  	return 0;
}
