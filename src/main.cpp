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
#include "SDL3/SDL_events.h"
#include "define.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_system.h>
#include <SDL3/SDL_video.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <physfs.h>
#include <unistd.h>
#ifdef windows
	#include <windows.h>
#endif
#include "binding.h"
#include "logger.h"
#include "eventthread.h"
#include "exception.h"
#include "i18n.h"
#include "icon.png.xxd"
#include "meow.h"
#include "modloader.h"
#include "portable.h"
#include "sharedstate.h"
#include "sunshine.h"
#include "memory.h"
#ifdef SUNSHINE_PROFILER
	#include "profiler.h"
#endif
#include <chrono>
#include <exception>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#ifdef STEAM
	#include "steamshim/steamshim_child.h"
#else
	#include "gamecontrollerdb.txt.xxd"
#endif

#ifndef VERSION_STRING
	#define VERSION_STRING "Unknown"
#endif

static void rgssThreadError(RGSSThreadData *rtData, const std::string &msg) {
	rtData->rgssErrorMsg = msg;
	rtData->ethread->requestTerminate();
	rtData->rqTermAck.set();
}

static int rgssThreadFun(void *userdata) {
	RGSSThreadData *threadData = static_cast<RGSSThreadData *>(userdata);
	SDL_Window *win = threadData->window;
	std::unique_ptr<IRenderContext> renderContext;
	try{
		renderContext.reset(createRenderContext(win));
		SharedState::initInstance(threadData);
	}catch(const Exception &exc){
		rgssThreadError(threadData, exc.msg);
		return 0;
	}

	/* Start script execution */
	scriptBinding->execute();
	threadData->rqTermAck.set();
	threadData->ethread->requestTerminate();
	SharedState::finiInstance();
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
  	conf.read(argc, argv);

	//fuck memory safity i need more SPEEEEEEEEEEEEEEEEEEEEEEEEEEED
  	SDL_SetHint("SDL_HINT_INVALID_PARAM_CHECKS", "1");

  	startTime = std::chrono::high_resolution_clock::now();
  	loadLanguageMetadata();
 	SDL_SetHint("SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS", "0");
 	SDL_SetAppMetadata("Oneshot: Sunshine", VERSION_STRING, "meow.catwindowteam.sunshine");
	#if unix_like
  		SDL_SetHint("SDL_HINT_VIDEO_X11_NET_WM_BYPASS_COMPOSITOR", "0");
  		SDL_SetHint("SDL_HINT_VIDEO_X11_ENABLE_XSYNC_EXT", "1");
	#elif windows
  		SDL_SetHint("SDL_HINT_WINDOWS_RAW_KEYBOARD", "1");
  		SDL_SetHint("SDL_HINT_WINDOWS_RAW_KEYBOARD_EXCLUDE_HOTKEYS", "1");
	#elif mkxp_android
  		SDL_SetHint(SDL_HINT_ANDROID_ALLOW_PERSISTENT_FOLDER_ACCESS, "1");
  		SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "1");
  		SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "1");
	#elif dos
  		SDL_SetHint("SDL_HINT_DOS_ALLOW_DIRECT_FRAMEBUFFER", "1");
	#endif

	/* initialize SDL first */
	if(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_GAMEPAD) == false)[[unlikely]]{
    	WarnMsg("Error initializing SDL: %s", SDL_GetError());
    	return 1;
  	}

	#ifdef STEAM
  		if(!STEAMSHIM_init())[[unlikely]]{
    		WarnMsg("Could not initialize Steamworks API");
    		SDL_Quit();
    		return 1;
  		}
	#endif

  	if (!EventThread::allocUserEvents())[[unlikely]]{
    	WarnMsg("Error allocating SDL user events");
    	return 1;
  	}

	/* Initialize physfs here so that config can call PHYSFS_getPrefDir */
	#ifdef mkxp_android
		PHYSFS_AndroidInit androidInit;
	  	androidInit.jnienv = SDL_GetAndroidJNIEnv();
	  	androidInit.context = SDL_GetAndroidActivity();
	  	PHYSFS_init((const char *)&androidInit);
	#else
	  	PHYSFS_init(argc > 0 ? argv[0] : "oneshot");
	#endif

	#if windows
		if(conf.debugMode == true){
	    	AllocConsole();
	    	freopen("CONOUT$", "w", stdout);
	    	freopen("CONOUT$", "w", stderr);
	  	}
	#endif

	#ifndef dos
  		if(!conf.gameFolder.empty()){
    		if(chdir(conf.gameFolder.c_str()) != 0)[[unlikely]]{
      			WarnMsg("Unable to switch into gameFolder %s", conf.gameFolder.c_str());
      			return 0;
    		}
  		}
	#endif

	// TODO: rewrite this shit
	#ifndef mkxp_android
  		std::string path;
  		if(!conf.gameFolder.empty()) {
    		if(conf.gameFolder == ".") {
    	  		path = std::filesystem::current_path().string();
    		}else{
      			path = std::filesystem::absolute(conf.gameFolder).string();
    		}
  		}else{
    		path = std::filesystem::current_path().string();
  		}

		#ifdef vita
  			std::string shit = "ux0:/data/Sunshine";
		#else
			std::string shit = SDL_GetUserFolder(SDL_FOLDER_HOME);
		#endif
  		std::ofstream out(std::filesystem::path(shit) / "sunshine");
  		if(!out){
    		WarnMsg("Failed to write game directory path to temp file, problems with journal app expected!");
  		}else{
    		out << path;
  		}
	#endif

  	if(TTF_Init() == false)[[unlikely]]{
		WarnMsg("Error initializing SDL_ttf: %s", SDL_GetError());
    	SDL_Quit();
    	return 1;
  	}

  	if(MIX_Init() == false)[[unlikely]]{
    	WarnMsg("Error initializing SDL_mixer: %s", SDL_GetError());
    	TTF_Quit();
    	SDL_Quit();
    	return 1;
  	}

 	SDL_Window *win = 0;
 	std::string windowError;
 	const std::vector<std::string> backends = renderBackendOrder();
  	for(size_t i = 0; i < backends.size() && !win; ++i) {
    	conf.renderer = backends[i];
    	SDL_GL_ResetAttributes();
    	setupRenderWindowAttributes();

    	Uint64 winFlags = renderWindowFlags() | SDL_WINDOW_INPUT_FOCUS | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    	SDL_Window *candidate = SDL_CreateWindow(conf.windowTitle, conf.defScreenW, conf.defScreenH, winFlags);
    	if(!candidate){
			windowError = SDL_GetError();
		    Warn_Log("cannot create window for backend ", backends[i], " - ", windowError);
      		continue;
    	}

    	if(probeRenderBackend(candidate)){
      		win = candidate;
      		Log("Render backend: ", backends[i]);
    	}else{
			windowError = SDL_GetError();
			Warn_Log("Render backend unavailable: ", backends[i], " - ", windowError);
			SDL_DestroyWindow(candidate);
			SDL_FlushEvents(SDL_EventType::SDL_EVENT_FIRST, SDL_EventType::SDL_EVENT_LAST);
    	}
  	}

  	if(!win){
    	WarnMsg("No usable render backend: %s", windowError.c_str());
    	MIX_Quit();
    	TTF_Quit();
    	SDL_Quit();
    	return 1;
  	}

  	if(conf.fullscreen)
    	SDL_SetWindowFullscreen(win, true);

	/* OSX and Windows have their own native ways of
	 * dealing with icons; don't interfere with them */
	#ifdef unix_like
		SDL_IOStream *iconSrc;
	    iconSrc = SDL_IOFromConstMem(assets_icon_png, assets_icon_png_len);
  		SDL_Surface *iconImg = IMG_Load_IO(iconSrc, true);
  		SDL_SetWindowIcon(win, iconImg);
  		SDL_DestroySurface(iconImg);
	#endif

  	SDL_AudioSpec spec{};
  	spec.format = SDL_AUDIO_F32;
  	spec.channels = 2;
  	spec.freq = 44100;
  	MIX_Mixer *mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec);
  	if(!mixer)[[unlikely]]{
    	WarnMsg("Error creating Mixer Device, check your system audio configuration");
    	SDL_DestroyWindow(win);
    	MIX_Quit();
    	TTF_Quit();
    	SDL_Quit();
    	return 1;
  	}

	EventThread eventThread;
	float refreshRate = 60.0f;
	SDL_DisplayID displayID = SDL_GetDisplayForWindow(win);
	const SDL_DisplayMode *mode = SDL_GetCurrentDisplayMode(displayID);
	if(mode != nullptr && mode->refresh_rate > 0.0f)
    	refreshRate = mode->refresh_rate;

  	RGSSThreadData rtData(&eventThread, win, mixer, refreshRate);
	#ifndef STEAM
  		/* Add controller bindings from embedded controller DB */
  		SDL_IOStream *controllerDB = SDL_IOFromConstMem(assets_gamecontrollerdb_txt, assets_gamecontrollerdb_txt_len);
  		SDL_AddGamepadMappingsFromIO(controllerDB, 1);
	#endif

  	int winW, winH;
  	SDL_GetWindowSize(win, &winW, &winH);
  	rtData.windowSizeMsg.post(Vec2i(winW, winH));

  	// Mount embeded in APK or VPK file assets archive, on Desktop don't do
  	// anyfing
  	mount_assets_archive();

	// some platforms can don't work properly with modloader 
	//so if something we just disable it.
	#ifdef SUNSHINE_MODLOADER
  		/* start modloader */
  		ModLoader(win);
  	#endif
  	/* Load and post key bindings */
  	rtData.bindingUpdateMsg.post(loadBindings());

  	/* Start RGSS thread */
  	SDL_Thread *rgssThread = SDL_CreateThread(rgssThreadFun, "rgss", &rtData);

	// profiller thread
  	#ifdef SUNSHINE_PROFILER
  		SDL_Thread *profilerThread = nullptr;
  		if(conf.profiler){
			profilerThread = SDL_CreateThread(profiler_thread, "profiler", &rtData);
		}
  	#endif

  	/* Start event processing */
  	eventThread.process(rtData);
  	/* Request RGSS thread to stop */
  	rtData.rqTerm.set();

  	/* Wait for RGSS thread response */
  	for (int i = 0; i < 1000; ++i) {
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
    	SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, conf.windowTitle, "The RGSS script seems to be stuck and Sunshine will now force quit", win);
  	}

	// profiller thread
  	#ifdef SUNSHINE_PROFILER
  		if(conf.profiler){
			SDL_WaitThread(profilerThread, 0);
		}
  	#endif
	
  	if(!rtData.rgssErrorMsg.empty()) {
    	ErrorMsg(rtData.rgssErrorMsg.c_str());
  	}

  	/* Clean up any remainin events */
  	eventThread.cleanup();
  	unloadLocale();
  	unloadLanguageMetadata();
  	#ifdef SUNSHINE_CRASH
  		if(show_crash_screen){
    		crash_screen(win);
  		}
  	#endif
  	MIX_DestroyMixer(mixer);
  	SDL_DestroyWindow(win);
  	MIX_Quit();
  	TTF_Quit();
  	SDL_Quit();
	#ifdef STEAM
  		STEAMSHIM_deinit();
	#endif
  	return 0;
}
