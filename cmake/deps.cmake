include(FindPackageHandleStandardArgs)
find_package(PkgConfig REQUIRED)
include(${CMAKE_SOURCE_DIR}/cmake/deps_config.cmake)

foreach(t IN LISTS fetch_deps_list)
    FetchContent_MakeAvailable(${t})
endforeach()

foreach(t IN LISTS targets)
    if(TARGET "${t}")
        message(STATUS "Configuring ${t}")
        target_compile_options(${t} PRIVATE 
        	"${COPT_NATIVE}" "${COPT_UNSAFE}" "${COPT_LTO}" 
        	"${COPT_C}" "${COPT_SANITIZER}"
        	"$<$<COMPILE_LANGUAGE:CXX>:${COPT_CXX}>"
        	"$<$<COMPILE_LANGUAGE:CXX>:${COPT_UNSAFE_CXX}>"
        	"${COPT_PLATFORM}"
        )

		if(SUNSHINE_LTO_ENABLED)
			message(STATUS "Configuring LTO for ${t}")
			set_property(TARGET ${t} PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
		endif()

		if(SUNSHINE_TRY_DIRECT_FLTO_ARG)
			target_compile_options(${t} PRIVATE -flto)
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

target_include_directories(${APP_TARGET} PRIVATE
	${CMAKE_SOURCE_DIR}/src
	${CMAKE_SOURCE_DIR}
	${CMAKE_BINARY_DIR}
	${BINDING_INCLUDE}
)

target_link_libraries(${APP_TARGET} PRIVATE
	SDL3_image::SDL3_image
	SDL3_ttf::SDL3_ttf
	SDL3_net::SDL3_net
	SDL3_mixer::SDL3_mixer
	SDL3::SDL3
	CLI11::CLI11
	ZLIB::ZLIBSTATIC
	PhysFS::PhysFS
	tsl::robin_map
	sigc-3.0
	rang
	${BINDING_LIBRARY}
)

if(SUNSHINE_SHADERS)
	target_link_libraries(${APP_TARGET} PRIVATE
		SDL3_shadercross::SDL3_shadercross-static
		spirv-cross-glsl
		spirv-cross-core
	)
endif()
