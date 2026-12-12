# shared compiler and linker options
if(CMAKE_BUILD_TYPE STREQUAL "Release")
	check_option(COPT_C
	    -O3
	    -fno-ident
	    -pipe
	    -ffunction-sections
	    -fdata-sections
	    -ffp-contract=fast
	    -fdelete-dead-exceptions
	    -fmerge-all-constants
	    ${EXTRA_COPT}
	)
	
	check_option(COPT_CXX
	    -fno-rtti
	)

	check_linker_option(LOPT_BASE
		LINKER:-O3
		LINKER:--gc-sections
		LINKER:--no-copy-dt-needed-entries
		LINKER:--icf=safe
		LINKER:--strip-all
		LINKER:--relax
		LINKER:--build-id=none
		LINKER:--as-needed
		LINKER:--no-whole-archive
		LINKER:-z,start-stop-gc
	)

	if(SUNSHINE_UNSAFE_OPTIMIZATIONS)
		check_option(COPT_UNSAFE
		  	-fstrub=disable
		  	-fno-hardcfr-check-exceptions
		  	-fno-hardcfr-check-returning-calls
		  	-fhardcfr-check-noreturn-calls=never
		  	-fno-stack-protector
		  	-fstack-check=no
		)
	
		check_option(COPT_UNSAFE_CXX
		  	-fvtable-verify=none
		  	-fno-enforce-eh-specs
		  	-fno-threadsafe-statics
		)

		if(SUNSHINE_GCC_GRAPHITE)
			check_option(COPT_GRAPHITE
        		-fgraphite
			    -floop-block
			    -fgraphite-identity
			    -floop-nest-optimize
			    -floop-parallelize-all
			    -floop-interchange
			)
			list(APPEND COPT_C ${COPT_GRAPHITE})
		endif()
	
		if(NOT WIN32)
			check_option(COPT_UNSAFE_CXX_UNWIND -fno-unwind-tables -fno-asynchronous-unwind-tables)
			list(APPEND COPT_UNSAFE_CXX ${COPT_UNSAFE_CXX_UNWIND})
		endif()
	endif()
else()
	check_option(COPT_C
		-g
		-pipe
		-Og
		-Wduplicated-branches
		-Wduplicated-cond
	)
endif()

if(SUNSHINE_NATIVE)
	  check_option(COPT_NATIVE
	    -march=native
	    -mtune=native
	  )
	add_compile_options(${COPT_NATIVE})
endif()

if(SUNSHINE_LTO)
	  check_option(COPT_LTO
	    -fdevirtualize-at-ltrans
	    -fwhole-program-vtables
	    -fvirtual-function-elimination
	  )
endif()

if(SUNSHINE_SANITIZERS)
	check_option(COPT_SANITIZER
	  -fsanitize=address
	  -fsanitize-address-use-after-scope
	  -fsanitize-trap=all
	)
endif()
