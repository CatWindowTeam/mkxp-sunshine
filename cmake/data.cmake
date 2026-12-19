set(SUNSHINE_LTO_ENABLED OFF)
set(EMBEDDED_INPUT
	shader/common.h
	shader/transSimple.frag
	shader/trans.frag
	shader/hue.frag
	shader/sprite.frag
	shader/worldMachine.frag
	shader/water.frag
	shader/crt.frag
	shader/tilemapWater.frag
	shader/plane.frag
	shader/gray.frag
	shader/bitmapBlit.frag
	shader/flatColor.frag
	shader/simple.frag
	shader/simpleColor.frag
	shader/simpleAlpha.frag
	shader/simpleAlphaUni.frag
	shader/dynamicLight.frag
	shader/flashMap.frag
	shader/obscured.frag
	shader/minimal.vert
	shader/simple.vert
	shader/simpleColor.vert
	shader/sprite.vert
	shader/tilemap.vert
	shader/blur.frag
	shader/blurH.vert
	shader/blurV.vert
	shader/simpleMatrix.vert
	assets/icon.png
	assets/crash.png
	assets/noise.png
	assets/niko1.png
	assets/niko2.png
	assets/niko3.png
	assets/the_modded_machine.png
)

# shared compiler and linker options
if(CMAKE_BUILD_TYPE STREQUAL "Release" OR CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
	check_option(COPT_C
	    -O3
	    -fno-ident
	    -pipe
	    -ffunction-sections
	    -fdata-sections
	    -ffp-contract=fast
	    -fno-math-errno
	    -fno-signed-zeros
	    -fexcess-precision=fast
	    -fdelete-dead-exceptions
	    -fmerge-all-constants
	    ${EXTRA_COPT}
	)
	
	check_option(COPT_CXX
	    -fno-rtti
	    -fimplicit-constexpr
	    -fstrict-enums
	    -fconstexpr-fp-except
	    -fno-enforce-eh-specs
	)

	check_linker_option(LOPT_BASE
		LINKER:-O3
		LINKER:--gc-sections
		LINKER:--no-copy-dt-needed-entries
		LINKER:--icf=safe
		LINKER:--relax
		LINKER:--build-id=none
		LINKER:--as-needed
		LINKER:--no-whole-archive
		LINKER:-z,start-stop-gc
	)

	if(NOT CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
		check_linker_option(LOPT_BASE_STRIP_DEBUG LINKER:--strip-all)
		list(APPEND LOPT_BASE ${LOPT_BASE_STRIP_DEBUG})
	endif()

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
		  	-fno-threadsafe-statics
		)
	endif()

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
	
	if(NOT WIN32 AND NOT DOS AND NOT CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
		check_option(COPT_UNSAFE_CXX_UNWIND -fno-unwind-tables -fno-asynchronous-unwind-tables)
		list(APPEND COPT_UNSAFE_CXX ${COPT_UNSAFE_CXX_UNWIND})
	endif()
	
	if(CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
		check_option(COPT_RELEASE_DEBUG -g)
		list(APPEND COPT_C ${COPT_RELEASE_DEBUG})
	endif()
else()
	check_option(COPT_C
		-g
		-pipe
		-Og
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

if(EMSCRIPTEN)
    set(COPT_PLATFORM 
		-sSUPPORT_LONGJMP=wasm
		-fwasm-exceptions
		-pthread
    )
elseif(DOS)
	set(CMAKE_POSITION_INDEPENDENT_CODE OFF)
	set(COPT_PLATFORM 
		-Wno-attributes -Wno-incompatible-pointer-types
	)
endif()
