# A separate WASM module so legacy movie support costs nothing at startup.
find_program(PLAYER_WEB_BASH bash REQUIRED)
get_filename_component(web_compiler_dir "${CMAKE_C_COMPILER}" DIRECTORY)
if(CMAKE_HOST_WIN32)
	set(web_command_path "${web_compiler_dir};$ENV{PATH}")
else()
	set(web_command_path "${web_compiler_dir}:$ENV{PATH}")
endif()
set(PLAYER_WEB_MOVIE_ARTIFACTS
	"${CMAKE_CURRENT_BINARY_DIR}/movie-decoder.js"
	"${CMAKE_CURRENT_BINARY_DIR}/movie-decoder.wasm"
	"${CMAKE_CURRENT_BINARY_DIR}/movie-decoder.LICENSE.txt")
add_custom_command(
	OUTPUT ${PLAYER_WEB_MOVIE_ARTIFACTS}
	COMMAND "${CMAKE_COMMAND}" -E env "PATH=${web_command_path}"
		"${PLAYER_WEB_BASH}" "${CMAKE_CURRENT_SOURCE_DIR}/builds/emscripten/build-movie-decoder.sh"
		"${CMAKE_CURRENT_BINARY_DIR}"
	DEPENDS src/platform/emscripten/movie_decoder.c builds/emscripten/build-movie-decoder.sh
	VERBATIM)
add_custom_target(player-movie-decoder DEPENDS ${PLAYER_WEB_MOVIE_ARTIFACTS})
add_dependencies(${EXE_NAME} player-movie-decoder)
if(PLAYER_WEB_JSPI)
	add_dependencies(${EXE_NAME}_asyncify player-movie-decoder)
endif()
