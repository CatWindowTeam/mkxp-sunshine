if(SUNSHINE_PORTABLE_TINYXXD)
	FetchContent_Declare(
	    fetch_tinyxxd_cmake
	    GIT_REPOSITORY https://github.com/CatWindowTeam/tinyxxd-cmake.git
	    GIT_SUBMODULES ""
	    GIT_SHALLOW TRUE
	    GIT_TAG main
	    GIT_PROGRESS TRUE
	)
	FetchContent_MakeAvailable(fetch_tinyxxd_cmake)
	set(XXD_DEPENCY tinyxxd)
	set(XXD_EXE ${CMAKE_TINYXXD_EXECUTABLE})
else()
	find_program(XXD_EXE
	  NAMES xxd tinyxxd xxd.exe
	  REQUIRED
	  HINTS
	    ENV PATH
	)
endif()

macro(ProcessWithXXDIn workdir outvar inputfile outdir)
	get_filename_component(basefile ${inputfile} NAME)
	set(outputfile ${outdir}/${basefile}.xxd)
	add_custom_command(
		OUTPUT ${outputfile}
		# and -n here to make sure we always have predictable variable names
		COMMAND ${XXD_EXE} -n "${inputfile}" -i ${inputfile} ${outputfile}
		WORKING_DIRECTORY ${workdir}
		DEPENDS ${inputfile} ${XXD_DEPENCY}
		COMMENT "Generating XXD for ${inputfile} [${XXD_EXE}]"
	)
	list(APPEND ${outvar} ${outputfile})
endmacro()

macro(Symbol_ProcessWithXXDIn workdir outvar inputfile outdir symbol)
	get_filename_component(basefile ${inputfile} NAME)
	set(outputfile ${outdir}/${basefile}.xxd)
	add_custom_command(
		OUTPUT ${outputfile}
		# and -n here to make sure we always have predictable variable names
		COMMAND ${XXD_EXE} -n ${symbol} -i ${inputfile} ${outputfile}
		WORKING_DIRECTORY ${workdir}
		DEPENDS ${inputfile} ${XXD_DEPENCY}
		COMMENT "Generating XXD for ${inputfile} with symbol ${symbol} [${XXD_EXE}]"
	)
	list(APPEND ${outvar} ${outputfile})
endmacro()

macro(ProcessWithXXD outvar inputfile outdir)
	ProcessWithXXDIn(${CMAKE_CURRENT_SOURCE_DIR} ${outvar} ${inputfile} ${outdir})
endmacro()

macro(Symbol_ProcessWithXXD outvar inputfile outdir symbol)
	Symbol_ProcessWithXXDIn(${CMAKE_CURRENT_SOURCE_DIR} ${outvar} ${inputfile} ${outdir} ${symbol})
endmacro()
