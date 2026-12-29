if(SUNSHINE_BINDING STREQUAL "ruby")
	FetchContent_Declare(
	    fetch_mruby_amalgam
	    GIT_REPOSITORY https://git.127x.ru/niko/mruby-amalgam.git
	    GIT_SHALLOW TRUE
	    GIT_TAG main
	    GIT_PROGRESS TRUE
	)

	FetchContent_MakeAvailable(fetch_mruby_amalgam)
	FetchContent_GetProperties(fetch_mruby_amalgam SOURCE_DIR MRUBY_AMALGAM_SRC)

	add_library(mruby STATIC "${MRUBY_AMALGAM_SRC}/mruby.c")

	target_compile_definitions(mruby PRIVATE
		MRB_UTF8_STRING
		MRB_MAIN_PROFILE
		MRB_NO_STDIO
	)

	if(DOS)
		target_compile_definitions(mruby PRIVATE MRB_NO_IO_PREAD_PWRITE)
	endif()

	if(SUNSHINE_LOWMEMORY)
		target_compile_definitions(mruby PRIVATE
			MRB_GC_STRESS
			MRB_NO_METHOD_CACHE
			KHASH_INITIAL_SIZE=16
			MRB_HEAP_PAGE_SIZE=256
		)
	endif()

	if(SUNSHINE_UNSAFE_OPTIMIZATIONS)
		target_compile_definitions(mruby PRIVATE
			MRB_STR_LENGTH_MAX=0
			MRB_ARY_LENGTH_MAX=0
		)
	else()
		target_compile_definitions(mruby PRIVATE MRB_STR_LENGTH_MAX=${SUNSHINE_BINDING_STR_LEN_MAX})
	endif()

	set(BINDING_LIBRARY mruby)
	set(BINDING_INCLUDE "${MRUBY_AMALGAM_SRC}")

	file(GLOB_RECURSE BINDING_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/bindings/mruby/*.h*")
	file(GLOB_RECURSE BINDING_SOURCE CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/bindings/mruby/*.c*")
	find_program(MRBC_EXE
		NAMES mrbc mrbc.exe
		REQUIRED
		HINTS
	  		ENV PATH
	  		/usr/local/mruby/mrbc/bin
	)

	add_custom_command(
		OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/module_rpg.mrb"
		COMMAND ${MRBC_EXE} "-o${CMAKE_CURRENT_BINARY_DIR}/module_rpg.mrb" "${CMAKE_CURRENT_SOURCE_DIR}/bindings/mruby/module_rpg.rb"
		WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
		DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/bindings/mruby/module_rpg.rb"
		COMMENT "Precompiling module_rpg.rb"
	)

	ProcessWithXXDIn(${CMAKE_CURRENT_BINARY_DIR} EMBEDDED_SOURCE "module_rpg.mrb" ".")

	# xScripts.rxdata
	if(SUNSHINE_BUILD_XSCRIPTS)
		add_subdirectory(scripts)
	endif()
else()
	message(FATAL_ERROR "unknown binding selected")
endif()
