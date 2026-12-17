// Where the times that a test measures are held to their limits. Every timed test of the core asks here. The limits are
// promises for the computers of members, so a test that does not hold them still prints what it measured.
#pragma once

#include <string_view>

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

namespace timing {

// Built for the iPadOS simulator (R-APP-908), which runs on a computer shared with others and is no iPad: no time is
// judged there. Known when compiled, since such a program runs nowhere else.
#if defined(__APPLE__) && TARGET_OS_SIMULATOR
inline constexpr bool SIMULATOR = true;
#else
inline constexpr bool SIMULATOR = false;
#endif

// Built for WebAssembly and run under Node (R-APP-908, the smoke build of the core). There a change waits 15 to 38 ms
// while another thread writes a large file, most likely because Node makes the file calls of all threads on one thread
// of its own (#218); until the web build settles how it writes files, a time that depends on that is not held to the
// limits of the app.
#if defined(__EMSCRIPTEN__)
inline constexpr bool WEBASSEMBLY = true;
#else
inline constexpr bool WEBASSEMBLY = false;
#endif

// Why this build is slower than the app, for the limits that only the app's own speed can keep; empty when it is not.
#if !defined(NDEBUG)
inline constexpr std::string_view SLOW_BUILD = "without optimisation";
#elif defined(__SANITIZE_ADDRESS__)
inline constexpr std::string_view SLOW_BUILD = "with sanitizers";
#elif defined(__has_feature)
#if __has_feature(address_sanitizer) || __has_feature(thread_sanitizer) || __has_feature(undefined_behavior_sanitizer)
inline constexpr std::string_view SLOW_BUILD = "with sanitizers";
#else
inline constexpr std::string_view SLOW_BUILD = "";
#endif
#else
inline constexpr std::string_view SLOW_BUILD = "";
#endif

} // namespace timing
