#https://stackoverflow.com/questions/53692348/cmake-platform-independent-binary-stripping-for-release-builds
if(SUNSHINE_STRIP)
	add_custom_command(
		TARGET
		${APP_TARGET}
		POST_BUILD
		COMMAND ${CMAKE_STRIP} --strip-section-headers --strip-debug --strip-unneeded ${APP_TARGET}
		COMMENT "Striping ${APP_TARGET}"
	)
endif()
