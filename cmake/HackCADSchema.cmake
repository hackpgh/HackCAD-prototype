# Writes the bytes of include/hackcad/hc_schema.json as a list of numbers that src/core/schema.cpp includes, so that the
# core checks commands against exactly the schema that is published. Numbers, because compilers limit the length of a text.
# Not a C++ file of its own: llvm-cov cannot read a library with an object file that has no functions.
set(schema "${PROJECT_SOURCE_DIR}/include/hackcad/hc_schema.json")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${schema}")
file(READ "${schema}" bytes HEX)
string(REGEX REPLACE "(..)" "0x\\1," bytes "${bytes}")
set(HACKCAD_GENERATED "${PROJECT_BINARY_DIR}/generated")
file(CONFIGURE OUTPUT "${HACKCAD_GENERATED}/hc_schema.inc" CONTENT "${bytes}\n")
