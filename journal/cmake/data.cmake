set(EMBEDDED_INPUT assets/icon.png assets/default.png)

# shared compiler and linker options
if(CMAKE_BUILD_TYPE STREQUAL "Release")
	check_option(COPT
	    "-O3"
	    "-fno-ident"
	    "-pipe"
	    "-ffunction-sections"
	    "-fdata-sections"
	    "-ffp-contract=fast"
	    "-fno-math-errno"
	    "-fno-trapping-math"
	    "-fno-signed-zeros"
	    "-fexcess-precision=fast"
	    "-fdelete-dead-exceptions"
	    "-fmerge-all-constants"
	    "-Xclang -fmerge-functions"
	    "-fstrub=disable"
	    "-fno-hardcfr-check-exceptions"
	    "-fno-hardcfr-check-returning-calls"
	    "-fhardcfr-check-noreturn-calls=never"
	    "-fno-stack-protector"
	    "-fstack-check=no"
	    "-flto"
	)

	check_linker_option(LOPT
		LINKER:-O3
		LINKER:--gc-sections
		LINKER:--no-copy-dt-needed-entries
		LINKER:--icf=safe
		LINKER:--relax
		LINKER:--strip-debug
		LINKER:--build-id=none
		LINKER:--as-needed
		LINKER:--no-whole-archive
		LINKER:-z,start-stop-gc
		-flto
	)
else()
	check_option(COPT
		-g
		-pipe
		-Og
	)
endif()
