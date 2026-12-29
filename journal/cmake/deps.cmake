foreach(t IN LISTS fetch_deps_list)
    FetchContent_MakeAvailable(${t})
endforeach()

foreach(t IN LISTS targets)
	message(STATUS "Configuring ${t}")
	target_compile_options(${t} PRIVATE "${COPT}")
endforeach()
