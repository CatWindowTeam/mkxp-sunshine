add_subdirectory("${CMAKE_SOURCE_DIR}/external/ZLIB" EXCLUDE_FROM_ALL)
if(DOS)
    target_compile_options(zlibstatic PRIVATE -U_LARGEFILE64_SOURCE)
    target_compile_options(zlibstatic INTERFACE -U_LARGEFILE64_SOURCE)
    target_compile_options(zlibstatic PUBLIC -U_LARGEFILE64_SOURCE)
endif()
add_subdirectory("${CMAKE_SOURCE_DIR}/external/PhysFS" EXCLUDE_FROM_ALL)
add_subdirectory("${CMAKE_SOURCE_DIR}/external/SDL" EXCLUDE_FROM_ALL)
add_subdirectory("${CMAKE_SOURCE_DIR}/external/SDL_mixer" EXCLUDE_FROM_ALL)
add_subdirectory("${CMAKE_SOURCE_DIR}/external/SDL_image" EXCLUDE_FROM_ALL)
add_subdirectory("${CMAKE_SOURCE_DIR}/external/SDL_ttf" EXCLUDE_FROM_ALL)
add_subdirectory("${CMAKE_SOURCE_DIR}/external/SDL_net" EXCLUDE_FROM_ALL)
add_subdirectory("${CMAKE_SOURCE_DIR}/external/sigc" EXCLUDE_FROM_ALL)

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
	FLAC
	sigc-3.0
	getopt
	utf8
	grabbag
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

foreach(t IN LISTS targets)
    if(TARGET "${t}")
        message(STATUS "Configuring ${t}")
        target_compile_options(${t} PRIVATE "${COPT_NATIVE}" "${COPT_UNSAFE}"
            								"${COPT_LTO}" "${COPT_C}" "${COPT_SANITIZER}"
            								"$<$<COMPILE_LANGUAGE:CXX>:${COPT_CXX}>"
            								"$<$<COMPILE_LANGUAGE:CXX>:${COPT_UNSAFE_CXX}>")
		if(SUNSHINE_LTO_ENABLED)
			message(STATUS "Configuring LTO for ${t}")
			set_property(TARGET ${t} PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
		endif()
    else()
        message(WARNING "${t} not found, skip")
    endif()
endforeach()

foreach(t IN LISTS targets_unity)
    if(TARGET "${t}")
        message(STATUS "Configuring unity build for ${t}")
		if(SUNSHINE_UNITY_BUILD)
			set_property(TARGET ${t} PROPERTY UNITY_BUILD TRUE)
			set_property(TARGET ${t} PROPERTY UNITY_BUILD_BATCH_SIZE 0)
			set_property(TARGET ${t} PROPERTY SKIP_UNITY_BUILD_INCLUSION TRUE)
		endif()       
    else()
        message(WARNING "${t} not found, skip")
    endif()
endforeach()




# -Wno-template-body for compatibility with latest GCC
# TODO: move -Wno-template-body to libsigc++
target_compile_options(sigc-3.0 PRIVATE "-Wno-template-body")
