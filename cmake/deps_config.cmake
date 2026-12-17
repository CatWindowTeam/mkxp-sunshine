FetchContent_Declare(
    fetch_sdl
    URL https://github.com/libsdl-org/SDL/archive/refs/tags/release-3.4.22.tar.gz
    EXCLUDE_FROM_ALL
)

FetchContent_Declare(
    fetch_sdl_image
    URL https://github.com/libsdl-org/SDL_image/archive/refs/tags/release-3.4.10.tar.gz
    EXCLUDE_FROM_ALL
)

FetchContent_Declare(
    fetch_sdl_net
    URL https://github.com/libsdl-org/SDL_net/archive/refs/tags/release-3.2.0.tar.gz
    EXCLUDE_FROM_ALL
)

FetchContent_Declare(
    fetch_rang
    URL https://github.com/agauniyal/rang/archive/refs/tags/v3.3.tar.gz
    EXCLUDE_FROM_ALL
)

FetchContent_Declare(
    fetch_sigc
    GIT_REPOSITORY https://github.com/libsigcplusplus/libsigcplusplus
    GIT_SUBMODULES ""
    GIT_SHALLOW TRUE
    GIT_TAG master
    GIT_PROGRESS TRUE
    EXCLUDE_FROM_ALL
)

FetchContent_Declare(
    fetch_physfs
    GIT_REPOSITORY https://github.com/icculus/physfs.git
    GIT_SHALLOW TRUE
    GIT_SUBMODULES ""
    GIT_TAG main
    GIT_PROGRESS TRUE
    EXCLUDE_FROM_ALL
)

FetchContent_Declare(
    fetch_zlib
    URL https://github.com/madler/zlib/archive/refs/tags/v1.4.tar.gz
    EXCLUDE_FROM_ALL
)

FetchContent_Declare(
    fetch_sdl_mixer
    GIT_REPOSITORY https://github.com/libsdl-org/SDL_mixer.git
    GIT_SUBMODULES_RECURSE TRUE
    GIT_SUBMODULES
		external/flac
		external/ogg
		external/vorbis
		external/opus
		external/opusfile
		external/tremor
		external/wavpack
    GIT_SHALLOW TRUE
    GIT_TAG main
    GIT_PROGRESS TRUE
    EXCLUDE_FROM_ALL
)

FetchContent_Declare(
    fetch_sdl_ttf
    GIT_REPOSITORY https://github.com/libsdl-org/SDL_ttf.git
    GIT_SUBMODULES
		external/freetype
		external/harfbuzz
    GIT_SUBMODULES_RECURSE TRUE
    GIT_SHALLOW TRUE
    GIT_TAG main
    GIT_PROGRESS TRUE
    EXCLUDE_FROM_ALL
)

FetchContent_Declare(
    fetch_robin_map
    URL https://github.com/Tessil/robin-map/archive/refs/tags/v1.4.1.tar.gz
    EXCLUDE_FROM_ALL
)

FetchContent_Declare(
    fetch_cli
    URL https://github.com/CLIUtils/CLI11/archive/refs/tags/v2.7.2.tar.gz
    EXCLUDE_FROM_ALL
)

set(fetch_deps_list
	fetch_rang
	fetch_sigc
	fetch_physfs
	fetch_zlib
	fetch_sdl
	fetch_sdl_image
	fetch_sdl_ttf
	fetch_sdl_mixer
	fetch_sdl_net
	fetch_robin_map
	fetch_cli
)

if(SUNSHINE_SHADERS)
	FetchContent_Declare(
    	fetch_sdl_shadercross
    	GIT_REPOSITORY https://github.com/libsdl-org/SDL_shadercross.git
    	GIT_SUBMODULES
			external/SPIRV-Cross
			external/SPIRV-Headers
			external/SPIRV-Tools
			external/DirectXShaderCompiler
    	GIT_SUBMODULES_RECURSE TRUE
    	GIT_SHALLOW TRUE
    	GIT_TAG main
    	GIT_PROGRESS TRUE
    	EXCLUDE_FROM_ALL
	)
	list(APPEND fetch_deps_list fetch_sdl_shadercross)
endif()

set(targets
	SDL3_net-static
	SDL3_image-static
	SDL3-static
	SDL3_ttf-static
	SDL3_mixer-static
	zlibstatic
	physfs-static
	wavpack
	ogg
	compat
	freetype
	libmpg123
	vorbisfile
	vorbis
	harfbuzz
	plutosvg
	plutovg
	vorbisenc
	FLAC
	sigc-3.0
	getopt
	utf8
	grabbag
	mruby
	spirv-cross-c
	spirv-cross-cpp
	spirv-cross-glsl
	spirv-cross-core
	SDL3_shadercross-static
	${APP_TARGET}
)

set(targets_unity
	sigc-3.0
	getopt
	utf8
	grabbag
	plutosvg
	harfbuzz
	vorbisfile
	compat
	ogg
	SDL3_net-static
)

set(BUILD_SHARED_LIBS OFF)
set(BUILD_TESTING OFF)
set(INSTALL_DOCS OFF)
set(SDL_POWER OFF)
set(SDL_NOTIFICATION OFF)
set(SDL_DISABLE_INSTALL_DOCS ON)
set(SDL_CAMERA OFF)
set(SDL_SENSOR OFF)
set(SDL_TRAY OFF)
set(SDL_TESTS OFF)
set(SDL_EXAMPLES OFF)
set(SDL_DISKAUDIO OFF)
set(SDL_DUMMYAUDIO OFF)
set(SDL_DUMMYCAMERA OFF)
set(SDL_DUMMYVIDEO OFF)
set(SDL_GPU_OPENXR OFF)
set(SDL_OFFSCREEN OFF)
set(SDL_OPENVR OFF)
set(SDL_PROCESS OFF)
set(SDL_VIRTUAL_JOYSTICK OFF)
set(SDL_X11_XTEST OFF)
set(SDL_X11_XSCRNSAVER OFF)
set(SDL_ASSERTIONS "disabled")
set(SDL_EXAMPLES_LINK_SHARED OFF)
set(SDL_STATIC ON)
set(SDL_SHARED OFF)
set(SDL_TEST_LIBRARY OFF)
set(SDL_LIBTHAI OFF)
set(SDL_FRIBIDI OFF)
set(SDLIMAGE_INSTALL OFF)
set(SDLIMAGE_INSTALL_CPACK OFF)
set(SDLIMAGE_INSTALL_MAN OFF)
set(SDLIMAGE_BACKEND_WIC OFF)
set(SDLIMAGE_TIF OFF)
set(SDLIMAGE_SAMPLES OFF)
set(SDLIMAGE_TESTS OFF)
set(SDLIMAGE_ANI OFF)
set(SDLIMAGE_AVIF OFF)
set(SDLIMAGE_BMP OFF)
set(SDLIMAGE_GIF OFF)
set(SDLIMAGE_JPG OFF)
set(SDLIMAGE_JXL OFF)
set(SDLIMAGE_LBM OFF)
set(SDLIMAGE_PCX OFF)
set(SDLIMAGE_PNG ON)
set(SDLIMAGE_PNM OFF)
set(SDLIMAGE_QOI OFF)
set(SDLIMAGE_SVG OFF)
set(SDLIMAGE_TGA OFF)
set(SDLIMAGE_WEBP OFF)
set(SDLIMAGE_XCF OFF)
set(SDLIMAGE_BACKEND_STB OFF)
set(SDLIMAGE_XPM OFF)
set(SDLIMAGE_XV OFF)
set(SDLIMAGE_ZLIB_SHARED OFF)
set(SDLIMAGE_DEPS_SHARED OFF)
set(SDLIMAGE_VENDORED ON)
set(SDLIMAGE_PNG_LIBPNG OFF)
set(SDLMIXER_VENDORED ON)
set(SDLMIXER_GME OFF)
set(SDLMIXER_INSTALL OFF)
set(SDLMIXER_TESTS OFF)
set(SDLMIXER_EXAMPLES OFF)
set(SDLMIXER_AIFF OFF)
set(SDLMIXER_WAVE ON)
set(SDLMIXER_VOC OFF)
set(SDLMIXER_AU OFF)
set(SDLMIXER_MP3 OFF)
set(SDLMIXER_FLAC ON)
set(SDLMIXER_MOD OFF)
set(SDLMIXER_MIDI OFF)
set(SDLMIXER_OPUS OFF)
set(SDLMIXER_VORBIS_STB OFF)
set(SDLMIXER_VORBIS_VORBISFILE ON)
set(SDLMIXER_VORBIS_TREMOR OFF)
set(SDLMIXER_WAVPACK ON)
set(SDLMIXER_DEPS_SHARED OFF)
set(ZLIB_BUILD_TESTING OFF)
set(ZLIB_BUILD_SHARED OFF)
set(ZLIB_BUILD_STATIC ON)
set(ZLIB_INSTALL OFF)
set(ZLIB_USE_STATIC_LIBS ON)
set(PHYSFS_ARCHIVE_ZIP ON)
set(PHYSFS_ARCHIVE_7Z OFF)
set(PHYSFS_ARCHIVE_GRP OFF)
set(PHYSFS_ARCHIVE_WAD OFF)
set(PHYSFS_ARCHIVE_HOG OFF)
set(PHYSFS_ARCHIVE_MVL OFF)
set(PHYSFS_ARCHIVE_QPAK OFF)
set(PHYSFS_ARCHIVE_SLB OFF)
set(PHYSFS_ARCHIVE_ISO9660 OFF)
set(PHYSFS_ARCHIVE_VDF OFF)
set(PHYSFS_BUILD_TEST OFF)
set(PHYSFS_DISABLE_INSTALL ON)
set(PHYSFS_BUILD_DOCS OFF)
set(PHYSFS_ARCHIVE_POD OFF)
set(PHYSFS_ARCHIVE_LECARCHIVES OFF)
set(PHYSFS_ARCHIVE_ROFS OFF)
set(PHYSFS_ARCHIVE_CSM OFF)
set(PHYSFS_BUILD_STATIC ON)
set(PHYSFS_BUILD_SHARED OFF)
set(PHYSFS_INSTALL OFF)
set(SDLNET_INSTALL OFF)
set(SDLNET_INSTALL_MAN OFF)
set(SDLNET_SAMPLES OFF)
set(SDLNET_SAMPLES_INSTALL OFF)
set(SDLNET_BUILD_SHARED_LIBS OFF)
set(CLI11_BUILD_EXAMPLES OFF)
set(CLI11_BUILD_TESTS OFF)
set(CLI11_BUILD_DOCS OFF)
set(CLI11_INSTALL OFF)
set(SDLTTF_INSTALL OFF)
set(SDLTTF_SAMPLES OFF)
set(SDLTTF_BUILD_SHARED_LIBS OFF)
set(SDLTTF_HARFBUZZ ON)
set(SDLTTF_PLUTOSVG ON)
set(SDLTTF_VENDORED ON)
set(SDLTTF_SAMPLES_INSTALL OFF)
set(SDLTTF_STRICT ON)
set(FT_DISABLE_BROTLI ON)
set(FT_DISABLE_ZLIB ON CACHE BOOL "freetype zlib option")
set(FT_DISABLE_BZIP2 ON CACHE BOOL "freetype bzip2 option")
set(FT_DISABLE_PNG ON CACHE BOOL "freetype png option")
set(WAVPACK_BUILD_PROGRAMS OFF)
set(WAVPACK_BUILD_COOLEDIT_PLUGIN OFF)
set(WAVPACK_BUILD_WINAMP_PLUGIN OFF)
set(SIGCPP_STATIC ON CACHE BOOL "Build Static library?")
set(SIGCPP_EXAMPLES OFF CACHE BOOL "Build examples")
set(SIGCPP_TESTS OFF CACHE BOOL "Build tests")
set(SIGCXX_DISABLE_DEPRECATED ON CACHE BOOL "Disable deprecated")
set(SPIRV_CROSS_STATIC ON)
set(SPIRV_CROSS_SHARED OFF)
set(SPIRV_CROSS_CLI OFF)
set(SPIRV_CROSS_ENABLE_TESTS OFF)
set(SPIRV_CROSS_ENABLE_GLSL ON)
set(SPIRV_CROSS_ENABLE_HLSL OFF)
set(SPIRV_CROSS_ENABLE_MSL OFF)
set(SPIRV_CROSS_ENABLE_CPP ON)
set(SPIRV_CROSS_ENABLE_REFLECT OFF)
set(SPIRV_CROSS_ENABLE_UTIL OFF)
set(SPIRV_CROSS_ENABLE_C_API ON)
set(SPIRV_CROSS_SKIP_INSTALL OFF)
set(BUILD_CXXLIBS OFF)
set(BUILD_PROGRAMS OFF)
set(BUILD_EXAMPLES OFF)
set(BUILD_DOCS OFF)
set(INSTALL_MANPAGES OFF)
set(INSTALL_PKGCONFIG_MODULES OFF)
set(INSTALL_CMAKE_CONFIG_MODULE OFF)
set(WITH_OGG OFF)
set(INSTALL_PKG_CONFIG_MODULE OFF)
set(INSTALL_CMAKE_PACKAGE_MODULE OFF)
set(OP_DISABLE_HTTP ON)
set(OP_DISABLE_DOCS ON)
set(OP_DISABLE_EXAMPLES ON)
set(WAVPACK_INSTALL_PKGCONFIG_MODULE OFF)
set(WAVPACK_INSTALL_DOCS OFF)
set(WAVPACK_INSTALL_CMAKE_MODULE OFF)
set(WAVPACK_ENABLE_LEGACY OFF)
set(WAVPACK_BUILD_PROGRAMS OFF)
set(WAVPACK_ENABLE_DSD OFF)
set(SDLSHADERCROSS_INSTALL_RUNTIME OFF)
set(SDLSHADERCROSS_INSTALL_MAN OFF)
set(SDLSHADERCROSS_INSTALL_CPACK OFF)
set(SDLSHADERCROSS_INSTALL OFF)
set(SDLSHADERCROSS_CLI_LEAKCHECK OFF)
set(SDLSHADERCROSS_CLI_STATIC OFF)
set(SDLSHADERCROSS_CLI OFF)
set(SDLSHADERCROSS_VENDORED ON)
set(SDLSHADERCROSS_SPIRVCROSS_SHARED OFF)
set(SDLSHADERCROSS_STATIC ON)
set(SDLSHADERCROSS_SHARED OFF)
set(SDLSHADERCROSS_DXC OFF)
set(SDLSHADERCROSS_TESTS OFF)
set(SDLSHADERCROSS_TESTS_TRACKMEM OFF)
set(SDLTTF_FREETYPE ON)
set(SDLTTF_PLUTOSVG OFF)
set(SDLTTF_HARFBUZZ ON)
if(DOS)
	set(SDLTTF_HARFBUZZ OFF)
endif()
if(SUNSHINE_UNSAFE_OPTIMIZATIONS)
	set(WITH_STACK_PROTECTOR OFF)
	set(OPUS_HARDENING OFF)
endif()
