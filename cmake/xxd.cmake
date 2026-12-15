find_program(XXD_EXE
  NAMES xxd tinyxxd xxd.exe
  REQUIRED
  HINTS
    ENV PATH
    /usr/bin /usr/local/bin .
)

macro(ProcessWithXXDIn workdir outvar inputfile outdir)
	get_filename_component(basefile ${inputfile} NAME)
	set(outputfile ${outdir}/${basefile}.xxd)
	add_custom_command(
		OUTPUT ${outputfile}
		# and -n here to make sure we always have predictable variable names
		COMMAND ${XXD_EXE} -n "${inputfile}" -i ${inputfile} ${outputfile}
		WORKING_DIRECTORY ${workdir}
		DEPENDS ${inputfile}
		COMMENT "Generating XXD for ${inputfile}"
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
		DEPENDS ${inputfile}
		COMMENT "Generating XXD for ${inputfile} with symbol ${symbol}"
	)
	list(APPEND ${outvar} ${outputfile})
endmacro()

macro(ProcessWithXXD outvar inputfile outdir)
	ProcessWithXXDIn(${CMAKE_CURRENT_SOURCE_DIR} ${outvar} ${inputfile} ${outdir})
endmacro()

macro(Symbol_ProcessWithXXD outvar inputfile outdir symbol)
	Symbol_ProcessWithXXDIn(${CMAKE_CURRENT_SOURCE_DIR} ${outvar} ${inputfile} ${outdir} ${symbol})
endmacro()
