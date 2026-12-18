Builds, checks and packages HackCAD the same way on a laptop and in CI. CMake builds three things in order: the core library `hackcad_core`, which has no Qt; the renderer; and the Qt app. Libraries come from a vcpkg manifest with one pinned baseline, so every machine builds the same versions (SRC-17#p7).

There is one CMake preset per target: `mac-arm64`, `linux-x64` and `win-x64` from the start, with the iPadOS and WebAssembly builds of the core as smoke builds. Nothing is cross-compiled except WebAssembly; CI runs on macOS, Linux and Windows machines on every push, because development happens on macOS and Linux and Windows problems must show up early (SRC-17#p7-8).

The commands from the project template, `cmake -S . -B build && cmake --build build` and `ctest --test-dir build`, stay valid. Coverage and documentation comments are measured and reported but do not fail a build; that was decided in the plan. Releases 0.1 to 0.3 are unsigned CI builds, and signed installers come with 1.0.


**As built.** The checks of P6 exist because three of the four systems of CI found mistakes that the Mac let pass (#179, #185). The lint is skipped where clang-tidy is not found (CMake looks on the PATH and then in Homebrew's llvm); GitHub's Linux job installs it and must run it. The checks are described on the implementation pages for the build and for CI.

The kernel is built with hidden inline functions (P7, K6) because on Linux an executable exports a weak inline function when a shared library it links also defines it, and the library's calls then bind to the executable's copy; under the sanitizers, a destructor instantiated in the loft code freed the mesher's list nodes through that copy (#30).
