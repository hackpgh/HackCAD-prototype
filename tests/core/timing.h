// Where the times that a test measures are held to their limits. Every timed test of the core asks here. The limits are
// promises for the computers of members, so a test that does not hold them still prints what it measured.
#pragma once

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <ratio>
#include <string_view>
#include <utility>
#include <vector>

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

/**
 * One run of a fixed piece of work like the solver's, in ms: Gaussian elimination of a dense matrix of 200 x 200 and 60,000 small
 * allocations in a map. It uses no code of HackCAD, so a change in the core makes it neither slower nor quicker.
 */
inline double calibration_ms() {
    const auto from = std::chrono::steady_clock::now();
    constexpr std::size_t N = 200;
    std::vector<double> a(N * N);
    std::uint64_t x = 88172645463325252ull;
    const auto dice = [&x] {
        x ^= x << 13;
        x ^= x >> 7;
        x ^= x << 17;
        return x;
    };
    for (auto &one : a)
        one = static_cast<double>(dice() % 1000) / 1000.0;
    for (std::size_t i = 0; i < N; ++i)
        a[i * N + i] += static_cast<double>(N);
    for (std::size_t c = 0; c < N; ++c) {
        std::size_t best = c;
        for (std::size_t r = c + 1; r < N; ++r)
            if (std::abs(a[r * N + c]) > std::abs(a[best * N + c]))
                best = r;
        for (std::size_t k = 0; k < N; ++k)
            std::swap(a[c * N + k], a[best * N + k]);
        for (std::size_t r = c + 1; r < N; ++r) {
            const double f = a[r * N + c] / a[c * N + c];
            for (std::size_t k = c; k < N; ++k)
                a[r * N + k] -= f * a[c * N + k];
        }
    }
    std::map<std::uint64_t, std::vector<double>> many;
    for (int i = 0; i < 60000; ++i) {
        auto &one = many[dice() % 2048];
        one.push_back(a[static_cast<std::size_t>(i) % a.size()]);
        if (one.size() > 6)
            (void)many.erase(dice() % 2048);
    }
    double sum = 0;
    for (const auto &one : many)
        for (const double v : one.second)
            sum += v;
    volatile double kept = sum;
    (void)kept;
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count();
}

// What calibration_ms() takes, as the median of 9 runs, on the computer where the limits of the definition were measured: an
// optimised build on a recent Mac (Apple M-series), where it takes 3.9 to 4.2 ms (#191).
inline constexpr double CALIBRATION_MS = 4.0;

/**
 * How many times slower this computer runs now than the one the limits were measured on, at least 1: the median of 9 runs of
 * calibration_ms() over CALIBRATION_MS. A limit that the definition sets on that computer is multiplied by it, so that a slower
 * machine (GitHub's Mac takes three times as long, its Linux and Windows twice) is judged by the same measure; since the work
 * uses no code of HackCAD, a part of the core that becomes slower still fails. Only for an optimised build (SLOW_BUILD empty).
 */
inline double slower() {
    std::array<double, 9> runs{};
    for (auto &one : runs)
        one = calibration_ms();
    std::sort(runs.begin(), runs.end());
    return std::max(1.0, runs[runs.size() / 2] / CALIBRATION_MS);
}

// The shortest of some runs of a measurement, in its own unit. Work of other programs only ever adds to a time, so one run
// that holds the limit shows what the program itself needs, and the first one ends it; what is too slow is so in every run.
// A run must do the work anew: one that a memory answers says nothing.
template <typename Once> double best_within(double limit, Once &&once, int runs = 8) {
    double best = once();
    for (int run = 1; run < runs && best > limit; ++run)
        best = std::min(best, static_cast<double>(once()));
    return best;
}

} // namespace timing
