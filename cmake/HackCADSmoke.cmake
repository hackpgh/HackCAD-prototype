# What the smoke builds of the core for iPadOS and WebAssembly need beyond the desktop (R-APP-908). The presets
# ios-arm64 and wasm build the core and its GoogleTest programs only (HACKCAD_BUILD_SHELL=OFF).
if(CMAKE_CROSSCOMPILING)
    # The test programs are listed when ctest runs them, in the simulator or in Node, not while they are built.
    set(CMAKE_GTEST_DISCOVER_TESTS_DISCOVERY_MODE PRE_TEST)
endif()

if(EMSCRIPTEN)
    # The flags of the libraries (cmake/triplets/wasm32-emscripten-threads.cmake): threads and WebAssembly exceptions.
    add_compile_options(-pthread -fwasm-exceptions)
    add_link_options(-pthread -fwasm-exceptions -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=8MB
        -sDEFAULT_PTHREAD_STACK_SIZE=2MB)
endif()

# The core as the module a web app would load: every function of the C interface and nothing else, so that its size
# is the size of the core with Open CASCADE (R-APP-908 C5). -g0: the debug information is nine tenths of the file.
if(EMSCRIPTEN)
    set(exports "")
    foreach(header IN ITEMS hc_api.h hc_depths.h hc_library.h) # hc_api.h and the headers it includes
        file(STRINGS "${PROJECT_SOURCE_DIR}/include/hackcad/${header}" declarations REGEX "^[a-z].*[ *]hc_[a-z_]+\\(")
        foreach(declaration IN LISTS declarations)
            string(REGEX MATCH "hc_[a-z_]+\\(" name "${declaration}")
            string(REPLACE "(" "" name "${name}")
            list(APPEND exports "_${name}")
        endforeach()
    endforeach()
    list(JOIN exports "," exports)
    file(CONFIGURE OUTPUT "${PROJECT_BINARY_DIR}/generated/module.cpp" CONTENT "// The core, linked alone.\n")
    add_executable(hackcad_core_module "${PROJECT_BINARY_DIR}/generated/module.cpp")
    target_link_libraries(hackcad_core_module PRIVATE hackcad_core)
    target_link_options(hackcad_core_module PRIVATE -g0 --no-entry "-sEXPORTED_FUNCTIONS=${exports}")
endif()
