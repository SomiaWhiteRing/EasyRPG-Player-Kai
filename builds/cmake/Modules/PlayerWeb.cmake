option(PLAYER_JS_BUILD_SHELL "Generate a standalone HTML launcher for the web player" OFF)
set(PLAYER_JS_GAME_URL "games/" CACHE STRING "Game URL/directory where the web player searches for games")
set(PLAYER_JS_OUTPUT_NAME "easyrpg-player" CACHE STRING "Output basename of the web player")
option(PLAYER_WEB_JSPI "Build a JSPI engine alongside the Asyncify fallback" ON)
set_property(SOURCE src/async_handler.cpp APPEND PROPERTY
	COMPILE_DEFINITIONS "EM_GAME_URL=\"${PLAYER_JS_GAME_URL}\"")

set(web_source_dir "${CMAKE_CURRENT_SOURCE_DIR}/resources/emscripten")
set(web_pre_js "${web_source_dir}/emscripten-pre.js")
set(web_post_js "${web_source_dir}/emscripten-post.js")

function(configure_web_engine target)
	target_link_options(${target} PRIVATE
		-sALLOW_MEMORY_GROWTH=1 -sENVIRONMENT=worker -sMODULARIZE=1
		-sEXPORT_NAME=createEasyRpgEngine -sSTACK_SIZE=2097152
		--bind "SHELL:--pre-js \"${web_pre_js}\"" "SHELL:--post-js \"${web_post_js}\""
		-sEXPORTED_RUNTIME_METHODS=FS,HEAPU8,HEAP16
		-sEXPORTED_FUNCTIONS=_main,_malloc,_free,_web_main_loop)
	target_link_libraries(${target} idbfs.js workerfs.js)
	set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS "${web_pre_js}" "${web_post_js}")
	set_target_properties(${target} PROPERTIES SUFFIX ".js")
endfunction()

configure_web_engine(${EXE_NAME})
set_target_properties(${EXE_NAME} PROPERTIES OUTPUT_NAME "${PLAYER_JS_OUTPUT_NAME}")
set(asyncify_target ${EXE_NAME})
set(PLAYER_WEB_ARTIFACTS "${CMAKE_CURRENT_BINARY_DIR}/${PLAYER_JS_OUTPUT_NAME}.wasm")
if(PLAYER_WEB_JSPI)
	target_compile_definitions(${EXE_NAME} PRIVATE PLAYER_WEB_JSPI=1)
	target_link_options(${EXE_NAME} PRIVATE -sJSPI=1 -sJSPI_EXPORTS=web_main_loop)

	set(asyncify_target ${EXE_NAME}_asyncify)
	add_executable(${asyncify_target} src/platform/emscripten/main.cpp)
	target_link_libraries(${asyncify_target} ${PROJECT_NAME})
	configure_web_engine(${asyncify_target})
	set_target_properties(${asyncify_target}
		PROPERTIES OUTPUT_NAME "${PLAYER_JS_OUTPUT_NAME}-asyncify")
	list(APPEND PLAYER_WEB_ARTIFACTS "${CMAKE_CURRENT_BINARY_DIR}/${PLAYER_JS_OUTPUT_NAME}-asyncify.wasm")
endif()
target_link_options(${asyncify_target} PRIVATE -sASYNCIFY=1 -sASYNCIFY_STACK_SIZE=524288)

foreach(web_file
		player-host.js player-worker.js player-audio.js player-audio-worker.js
		player-files.js player-movie.js player-movie-worker.js player-video-export.js
		mp4-muxer.js mp4-muxer.LICENSE.txt)
	configure_file("${web_source_dir}/${web_file}" "${CMAKE_CURRENT_BINARY_DIR}/${web_file}" COPYONLY)
	list(APPEND PLAYER_WEB_ARTIFACTS "${CMAKE_CURRENT_BINARY_DIR}/${web_file}")
endforeach()

if(PLAYER_JS_BUILD_SHELL)
	set(web_shell "${CMAKE_CURRENT_BINARY_DIR}/${PLAYER_JS_OUTPUT_NAME}.html")
	configure_file("${web_source_dir}/emscripten-shell.html" "${web_shell}" @ONLY)
	list(APPEND PLAYER_WEB_ARTIFACTS "${web_shell}")
endif()

include(PlayerWebMovie)
list(APPEND PLAYER_WEB_ARTIFACTS ${PLAYER_WEB_MOVIE_ARTIFACTS})
