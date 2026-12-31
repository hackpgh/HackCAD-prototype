// Starts many threads that use the geometry kernel together, as the first use of it in this process (A-KERN-1 K5, #419).
// What the kernel sets up on its first use can be tried once per process only, so first_use_test starts this program many times.
//
//   first_use_child lines <threads>      every thread hides the lines of a block of its own
//   first_use_child plane <threads>      every thread asks for the plane that all flat edges share, inside `guarded`
//   first_use_child bare <threads>       the same without `guarded`: how often this machine makes the threads collide
//   first_use_child outlines <threads>   threads hide the lines of round shapes of different sizes, and compare them with those
//                                        that each shape gives alone
//
// It ends with 0 when all went well, with 3 when threads got different planes and with 4 when a view differed.
#include "core/kernel/hidden_lines.h"
#include "core/kernel/history.h"
#include "core/kernel/inside.h"

#include <atomic>
#include <charconv>
#include <cstring>
#include <functional>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include <BRepLib.hxx>
#include <Geom_Plane.hxx>

namespace {

constexpr int DIFFERENT_PLANES = 3, DIFFERENT_LINES = 4, FAILED = 5;

/** Runs `work(i)` on this many threads, which wait for each other without sleeping and begin together. */
void together(int threads, const std::function<void(int)> &work) {
    std::atomic<int> waiting = threads;
    std::vector<std::jthread> all;
    for (int i = 0; i < threads; ++i)
        all.emplace_back([&, i] {
            --waiting;
            while (waiting > 0) {
            }
            work(i);
        });
}

std::vector<double> numbers_of(const kernel::Shape &shape) {
    const auto seen = kernel::hidden_lines({shape}, {.direction = {0.48, 0.6, -0.64}, .right = {0.8, 0, 0.6}}, false);
    std::vector<double> numbers;
    if (seen)
        for (const auto &edge : seen->edges) {
            numbers.push_back(edge.hidden ? 1 : 0);
            numbers.insert(numbers.end(), edge.shape.numbers.begin(), edge.shape.numbers.end());
        }
    return numbers;
}

int lines(int threads) {
    std::vector<kernel::Shape> blocks;
    for (int i = 0; i < threads; ++i)
        blocks.push_back(*kernel::box(40, 30, 20));
    std::atomic<bool> well = true;
    together(threads, [&](int i) {
        if (!kernel::hidden_lines({blocks[static_cast<std::size_t>(i)]}, {.direction = {0, 0, -1}, .right = {1, 0, 0}}, false))
            well = false;
    });
    return well ? 0 : FAILED;
}

int plane(int threads, bool guarded) {
    std::vector<const Geom_Plane *> planes(static_cast<std::size_t>(threads));
    together(threads, [&](int i) {
        auto &mine = planes[static_cast<std::size_t>(i)];
        if (guarded)
            static_cast<void>(kernel::guarded([&]() -> kernel::Result<int> {
                mine = BRepLib::Plane().get();
                return 0;
            }));
        else
            mine = BRepLib::Plane().get();
    });
    for (const auto *one : planes)
        if (one != planes.front() || !one)
            return DIFFERENT_PLANES;
    return 0;
}

/** A vase of this size: its side is a face without a formula, whose outline the kernel has to search for. */
kernel::Shape vase(double size) {
    kernel::Profile half;
    half.plane = kernel::Plane{.origin = {0, 0, 0}, .x_axis = {1, 0, 0}, .normal = {0, -1, 0}};
    const kernel::Point2 bottom{size, 0}, top{size * 0.6, size * 3};
    half.outer = {kernel::Line{{0, 0}, bottom},
                  kernel::Bezier{.poles = {bottom, {size * 2.5, size}, {size * 0.2, size * 2}, top}},
                  kernel::Line{top, {0, size * 3}}, kernel::Line{{0, size * 3}, {0, 0}}};
    return kernel::revolve_traced(half, {.origin = {0, 0, 0}, .direction = {0, 0, 1}}, 360)->shape;
}

int outlines(int threads) {
    std::vector<kernel::Shape> vases;
    std::vector<std::vector<double>> alone;
    for (int i = 0; i < threads; ++i) {
        vases.push_back(vase(i % 2 ? 300 + i : 2 + i * 0.5));
        alone.push_back(numbers_of(vases.back()));
        if (alone.back().empty())
            return FAILED;
    }
    std::atomic<bool> same = true;
    together(threads, [&](int i) {
        for (int round = 0; round < 20; ++round)
            if (numbers_of(vases[static_cast<std::size_t>(i)]) != alone[static_cast<std::size_t>(i)])
                same = false;
    });
    return same ? 0 : DIFFERENT_LINES;
}

} // namespace

int main(int count, char **arguments) {
    int threads = 0;
    if (count != 3 || std::from_chars(arguments[2], arguments[2] + std::strlen(arguments[2]), threads).ec != std::errc{} || threads < 1)
        return 2;
    const std::string_view what = arguments[1];
    return what == "lines"      ? lines(threads)
           : what == "plane"    ? plane(threads, true)
           : what == "bare"     ? plane(threads, false)
           : what == "outlines" ? outlines(threads)
                                : 2;
}
