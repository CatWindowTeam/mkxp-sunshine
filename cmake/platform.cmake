# Platform specific bullshit
if(NOT VITA AND NOT ANDROID)
	set_target_properties(${APP_TARGET} PROPERTIES BUILD_RPATH "$ORIGIN" INSTALL_RPATH "$ORIGIN")
endif()

set(API_ONESHOT_EXTENSIONS_XFCE_ENABLED OFF)

macro(detect_de_pkgs)
	find_package(PkgConfig REQUIRED)
    if(SUNSHINE_ONESHOT_EXTENSIONS_XFCE)
    	pkg_check_modules(XFCE IMPORTED_TARGET libxfconf-0)
    	if(XFCE_FOUND)
    	    message(STATUS "libxfconf-0 FOUND!")
    	    target_compile_definitions(${APP_TARGET} PRIVATE API_ONESHOT_EXTENSIONS_XFCE=1)
    	    target_link_libraries(${APP_TARGET} PRIVATE PkgConfig::XFCE)
    	    set(API_ONESHOT_EXTENSIONS_XFCE_ENABLED ON)
    	else()
    	    message(WARNING "libxfconf-0 NOT FOUND!")
    	endif()
    endif()
    pkg_check_modules(GIO REQUIRED IMPORTED_TARGET gio-2.0)
    target_link_libraries(${APP_TARGET} PRIVATE PkgConfig::GIO)
endmacro()

set(UNIX_SYSTEMS Linux FreeBSD OpenBSD NetBSD)
set(ENABLE_JOURNAL ON)

if(EMSCRIPTEN)
    set_target_properties(${APP_TARGET} PROPERTIES SUFFIX ".html")
    target_link_options(${APP_TARGET} PRIVATE --embed-file "${EMSCRIPTEIN_ASSETS_PATH}")
   	#target_link_options(${APP_TARGET} PRIVATE --shell-file "${CMAKE_CURRENT_SOURCE_DIR}/misc/shell.html")
    # this can make game slower, but SunshineEngine depends on it, TODO: Wasm exceptions
    target_compile_options(${APP_TARGET} PRIVATE -sDISABLE_EXCEPTION_CATCHING=0)
    add_compile_options(-fexceptions)
    set(ENABLE_JOURNAL OFF)
elseif(VITA)
	set(ENABLE_JOURNAL OFF)
	target_link_libraries(${APP_TARGET} PRIVATE webp sharpyuv)
elseif(DOS)
	set(ENABLE_JOURNAL OFF)
	set(CMAKE_POSITION_INDEPENDENT_CODE OFF)
	add_compile_options(-Wno-attributes -Wno-incompatible-pointer-types)
	# for ZLIB
	set_property(TARGET ${APP_TARGET} PROPERTY CXX_EXTENSIONS ON)
elseif(TERMUX)
	# Termux support still broken.
    #https://github.com/termux/termux-packages/blob/master/x11-packages/sdl3/build.sh
    target_link_libraries(${APP_TARGET} PRIVATE android-shmem)
    #patch SDL3 sources for Termux
    execute_process(COMMAND find external/SDL -type f -exec sed -i -e "s/\\([^A-Za-z0-9_]__ANDROID\\)\\(__[^A-Za-z0-9_]\\)/\\1_NO_TERMUX\\2/g" -e "s/\\([^A-Za-z0-9_]__ANDROID\\)__$/\\1_NO_TERMUX__/g" "{}" + WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    target_link_options(${APP_TARGET} PRIVATE -municode -static-libgcc -static-libstdc++)
	target_compile_definitions(${APP_TARGET} PRIVATE UNICODE)
	target_link_libraries(${APP_TARGET} PRIVATE secur32 shlwapi winmm mingw32)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Android")
	# if we even need this?
	target_link_libraries(${APP_TARGET} PRIVATE log)
    if(TERMUX)
		detect_de_pkgs()
    endif()
elseif(CMAKE_SYSTEM_NAME IN_LIST UNIX_SYSTEMS)
    detect_de_pkgs()
endif()


if(NOT ENABLE_JOURNAL)
	target_compile_definitions(${APP_TARGET} PRIVATE SUNSHINE_JOURNAL_DISABLE)
	set(SDLNET_STUB_ONLY ON)
endif()
