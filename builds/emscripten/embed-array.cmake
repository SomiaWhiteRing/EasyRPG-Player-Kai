file(READ "${INPUT}" bytes HEX)
string(REGEX REPLACE "(..)" "0x\\1," bytes "${bytes}")
file(WRITE "${OUTPUT}" "static constexpr unsigned char maniac_array_wasm[] = {${bytes}};\n")
