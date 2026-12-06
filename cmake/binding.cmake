if(SUNSHINE_BINDING STREQUAL "ruby")
	set(mruby_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/external/mruby/mruby.c")
#	set_source_files_properties(${mruby_SOURCES} PROPERTIES LANGUAGE CXX)	
	add_library(mruby STATIC ${mruby_SOURCES})
	if(SUNSHINE_LTO)
		set_property(TARGET mruby PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
	endif()
	target_compile_options(mruby PRIVATE "${COPT_NATIVE}" "${COPT_UNSAFE}" "${COPT_LTO}" "${COPT_C}" "${COPT_SANITIZER}")
	target_compile_definitions(mruby PRIVATE MRB_UTF8_STRING MRB_MAIN_PROFILE MRB_NO_STDIO)

	set(BINDING_INCLUDE "${CMAKE_CURRENT_SOURCE_DIR}/external/mruby")
	set(BINDING_LIBRARY mruby)
	
	file(GLOB_RECURSE BINDING_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/bindings/mruby/*.h*")
	file(GLOB_RECURSE BINDING_SOURCE CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/bindings/mruby/*.c*")
	find_program(MRBC_EXE NAMES mrbc mrbc.exe REQUIRED)

	add_custom_command(
		OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/module_rpg.mrb"
		COMMAND ${MRBC_EXE} "-o${CMAKE_CURRENT_BINARY_DIR}/module_rpg.mrb" "${CMAKE_CURRENT_SOURCE_DIR}/bindings/mruby/module_rpg.rb"
		WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
		DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/bindings/mruby/module_rpg.rb"
		COMMENT "Precompiling module_rpg.rb"
	)
	
	ProcessWithXXDIn(${CMAKE_CURRENT_BINARY_DIR} EMBEDDED_SOURCE "module_rpg.mrb" ".")
elseif(SUNSHINE_BINDING STREQUAL "cruby")
	message(FATAL_ERROR "MRI binding is deprecated")
elseif(SUNSHINE_BINDING STREQUAL "benchmark")
	file(GLOB_RECURSE BINDING_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/bindings/benchmark/*.h*")
	file(GLOB_RECURSE BINDING_SOURCE CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/bindings/benchmark/*.c*")
else()
	message(FATAL_ERROR "unknown binding selected")
endif()
