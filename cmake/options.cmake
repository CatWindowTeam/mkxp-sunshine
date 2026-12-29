include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/check.cmake)
include(CMakeDependentOption)

macro(option_with_define NAME DESC DEFAULT_STATE)
	option(${NAME} "${DESC}" ${DEFAULT_STATE})
	if(${NAME})
		add_definitions("-D${NAME}")
	endif()
endmacro()

# Options
option(SUNSHINE_NATIVE "Use native instructions,for local use only" OFF)
option_with_define(RENDER_GL_MKXP_OPENGL_ES2 "In gl-mkxp, use OpenGLL ES2 isntead of Desktop OpenGL" OFF)
set(SUNSHINE_VERSION_STRING "0.3.0" CACHE STRING "Version string")
set(SUNSHINE_DEFAULT_RENDER_BACKEND "gl-mkxp" CACHE STRING "Default render backend")
set(SUNSHINE_BINDING "ruby" CACHE STRING "Binding to use")
cmake_dependent_option(SUNSHINE_LTO "Use LTO optimization" ON "NOT WIN32" OFF)
option(SUNSHINE_BUILD_XSCRIPTS "Build xScripts.rxdata" ON)
option(SUNSHINE_GCC_GRAPHITE "Use GCC Graphite" ON)
option(SUNSHINE_PORTABLE_TINYXXD "Build TinyXXD and use instead of using system XXD/TinyXXD" OFF)
option(SUNSHINE_SANITIZERS "Enable sanitizers" OFF)
option(SUNSHINE_UNITY_BUILD "Use CMake Unity builds" OFF)
option(SUNSHINE_STRIP "Strip binary with 'strip'" OFF)
option(SUNSHINE_LOWMEMORY "Enable tweaks for enviroments with small RAM size" OFF)
option(SUNSHINE_TRY_DIRECT_FLTO_ARG "Force LTO optimization via -flto flags instead of CMake options" OFF)
set(SUNSHINE_ASSETS_PATH "" CACHE STRING "Path to SunshineAssets")
set(SUNSHINE_BINDING_STR_LEN_MAX 10485760000)
option(SUNSHINE_ONESHOT_EXTENSIONS_XFCE "Support for wallpaper setter for xfce4, libxfconf required " ON)
option_with_define(RENDER_SIMPLE "Build with simple render backend" ON)
option_with_define(RENDER_GPU "Build with GPU render backend" ON)
option_with_define(RENDER_GL_MKXP "Build with gl-mkxp render backend" ON)
option_with_define(SUNSHINE_UNSAFE_OPTIMIZATIONS "Allow unsafe optimizations" OFF)
option_with_define(SUNSHINE_MODLOADER "Enable support for Modloader" ON)
option_with_define(SUNSHINE_COLORED_TERMINAL_OUTPUT "Colored terminal output" ON)
option_with_define(SUNSHINE_SHADERS "Shaders support for gl-mkxp and gpu render backends" ON)
if(SUNSHINE_UNSAFE_OPTIMIZATIONS)
	#external/SDL/src/stdlib/SDL_malloc.c
	add_definitions(-DINSECURE -DCLI11_DISABLE_EXTRA_VALIDATORS)
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
add_definitions(
	-DVERSION_STRING="${SUNSHINE_VERSION_STRING}"
	-DDEFAULT_RENDER_BACKEND="${SUNSHINE_DEFAULT_RENDER_BACKEND}"
	-DPHYSFS_NO_CDROM_SUPPORT
)
