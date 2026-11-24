# libpng and FreeType use setjmp/longjmp. The EasyRPG SDK builds them for
# JavaScript longjmp, so rebuild those two archives for native Wasm exceptions.
# For other SDKs supply matching libraries through PNG_LIBRARY and FREETYPE_LIBRARY.
if(PNG_LIBRARY)
	return()
endif()

foreach(web_sdk_path IN LISTS PLAYER_PREFIX_PATH_APPEND)
	if(NOT EXISTS "${web_sdk_path}/../shared/packages.sh"
			OR NOT EXISTS "${web_sdk_path}/emsdk-portable/emsdk_env.sh")
		continue()
	endif()

	find_program(PLAYER_WEB_BASH bash REQUIRED)
	set(web_native_prefix "${CMAKE_CURRENT_BINARY_DIR}/web-native-deps")
	set(web_native_script "${CMAKE_CURRENT_SOURCE_DIR}/builds/emscripten/build-native-exception-deps.sh")
	set(web_native_png "${web_native_prefix}/lib/libpng16.a")
	set(web_native_freetype "${web_native_prefix}/lib/libfreetype.a")
	add_custom_command(
		OUTPUT "${web_native_png}" "${web_native_freetype}"
		COMMAND "${PLAYER_WEB_BASH}" "${web_native_script}" "${web_sdk_path}" "${web_native_prefix}"
		DEPENDS "${web_native_script}" "${web_sdk_path}/../shared/packages.sh" "${CMAKE_C_COMPILER}"
		VERBATIM)
	add_custom_target(player-web-native-dependencies DEPENDS "${web_native_png}" "${web_native_freetype}")
	add_dependencies(${PROJECT_NAME} player-web-native-dependencies)
	break()
endforeach()
