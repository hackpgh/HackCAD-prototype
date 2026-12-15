# vcpkg's wasm32-emscripten, with threads and WebAssembly exceptions (R-APP-908). The core starts threads, and the
# linker refuses to put code built without threads into a program with them; Open CASCADE throws exceptions, which
# Emscripten does not catch unless asked to. Every library and HackCAD's own code are built with the same two flags.
include("${VCPKG_ROOT_DIR}/triplets/community/wasm32-emscripten.cmake")
set(VCPKG_C_FLAGS "-pthread -fwasm-exceptions")
set(VCPKG_CXX_FLAGS "-pthread -fwasm-exceptions")
set(VCPKG_LINKER_FLAGS "-pthread -fwasm-exceptions")
set(VCPKG_BUILD_TYPE release)
