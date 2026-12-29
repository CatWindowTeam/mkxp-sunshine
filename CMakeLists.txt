cmake_minimum_required(VERSION 3.20)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
    message(FATAL_ERROR "In-source builds are disabled. Use: cmake -S . -B build")
endif()

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release)
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
project(oneshot C CXX)
include(CheckIPOSupported)
include(FetchContent)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/options.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/xxd.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/check.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/data.cmake)

if(SUNSHINE_LTO)
	check_ipo_supported(RESULT ipo_supported OUTPUT ipo_error LANGUAGES CXX)
	if(ipo_supported)
	  	set(SUNSHINE_LTO_ENABLED ON)
	else()
	    message(FATAL_ERROR "IPO/LTO is not supported: ${ipo_error}")
	endif()
endif()

# configure binding
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/binding.cmake)
# find src, embeds and binding src
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/source.cmake)
# add_executable
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/add_exec.cmake)
# platform specific deps and tweaks
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/platform.cmake)
# work with deps
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/deps.cmake)
# striping
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/strip.cmake)

# linker
target_link_options(${APP_TARGET} PRIVATE ${LOPT_BASE})
target_compile_options(${APP_TARGET} PRIVATE -Wno-write-strings)
if(SUNSHINE_TRY_DIRECT_FLTO_ARG)
	target_compile_options(${APP_TARGET} PRIVATE -flto)
endif()


message(STATUS "")
message(STATUS "----------------------------")
message(STATUS "Version: ${SUNSHINE_VERSION_STRING}")
message(STATUS "Native build: ${SUNSHINE_NATIVE}")
message(STATUS "LTO: ${SUNSHINE_LTO}")
message(STATUS "OpenGL ES 2.0 in gl-mkxp enebled: ${SUNSHINE_USE_OPENGL_ES2}")
message(STATUS "Binding: ${SUNSHINE_BINDING}")
message(STATUS "Build xScripts.rxdata: ${SUNSHINE_BUILD_XSCRIPTS}")
message(STATUS "Colored terminal output: ${SUNSHINE_COLORED_TERMINAL_OUTPUT}")
message(STATUS "Modloader enables: ${SUNSHINE_MODLOADER}")
message(STATUS "Unsafe optimizations: ${SUNSHINE_UNSAFE_OPTIMIZATIONS}")
message(STATUS "Render backends: simple, gpu, gl-mkxp - ${RENDER_SIMPLE}, ${RENDER_GPU}, ${RENDER_GL_MKXP}")
message(STATUS "Oneshot API extensions XFCE support enabled? ${SUNSHINE_API_ONESHOT_EXTENSIONS_XFCE_ENABLED}")
