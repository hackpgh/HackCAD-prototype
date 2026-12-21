// A program for the tests to kill: it works on a project and never closes it. And one that may crash: it reads what is
// damaged, and ends with 0 when it lived through all of it.
//
//   crash_child work <recovery folder> <report> <seed>   random changes; each ID goes into the report when it is done
//   crash_child hold <recovery folder> <report> <file>   opens a project, changes it and keeps it open
//   crash_child save <file> <report>                     stops in the middle of saving the project
//   crash_child damaged <report> <file> <first> <last>   reads a kept shape with the damages of these numbers; each number
//                                                        goes into the report before it is tried
//   crash_child project <report> <file>                  opens a project; the report says why each body cannot be made
#include "core/bodies.h"
#include "core/disk.h"
#include "core/files.h"
#include "core/session.h"

#include "commands.h"
#include "damage.h"
#include "random_work.h"

#include <chrono>
#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {

// Adds a line to a file so that it is there even when this program is killed right after.
void report(const std::string &path, const std::string &line) {
    std::error_code error;
    const auto file = disk::open(disk::native(path), "ab", error);
    if (!file || disk::real().write(file.get(), line + "\n"))
        throw std::runtime_error("no report");
}

[[noreturn]] void wait_for_the_end() {
    while (true)
        std::this_thread::sleep_for(std::chrono::seconds(1));
}

// Writes the first half, says so and hangs.
struct HalfDisk : disk::Disk {
    std::string report_path;
    std::error_code write(std::FILE *file, std::string_view bytes) override {
        Disk::write(file, bytes.substr(0, bytes.size() / 2));
        report(report_path, "half");
        wait_for_the_end();
    }
};

std::unique_ptr<core::Session> open_session(const std::string &path, const core::Recovery &recovery) {
    auto opened = core::Session::open(path, {}, recovery);
    auto session = std::get<std::unique_ptr<core::Session>>(std::move(opened));
    if (!std::holds_alternative<std::uint64_t>(session->execute(commands::part("Unsaved"))))
        throw std::runtime_error("the change was refused");
    return session;
}

std::string bytes_of(const std::string &path) {
    auto read = disk::read(path);
    return std::get<std::string>(std::move(read));
}

void read_damaged(const std::string &report_path, const std::string &text, unsigned first, unsigned last) {
    for (auto number = first; number <= last; ++number) {
        report(report_path, std::to_string(number));
        if (damage::read(damage::changed(text, number)))
            report(report_path, "read");
    }
}

void open_project(const std::string &report_path, const std::string &path) {
    const auto opened = core::open(path);
    const auto &model = std::get<core::Project>(opened).model;
    report(report_path, "open");
    for (const auto *body : {"extrude-1", "mirror-1", "import-1"})
        if (const auto made = core::solid(model, body)) {
            if (*made)
                damage::use((**made)->shape);
            report(report_path, body + std::string(": ") + (*made ? "ok" : made->failure().reason));
        }
}

/** Whether it came to an end of its own. */
bool run(const std::vector<std::string> &arguments) {
    const auto &mode = arguments.at(0);
    if (mode == "damaged") {
        read_damaged(arguments.at(1), bytes_of(arguments.at(2)), static_cast<unsigned>(std::stoul(arguments.at(3))),
                     static_cast<unsigned>(std::stoul(arguments.at(4))));
        return true;
    }
    if (mode == "project") {
        open_project(arguments.at(1), arguments.at(2));
        return true;
    }
    core::Recovery recovery;
    if (mode == "save") {
        HalfDisk half;
        half.report_path = arguments.at(2);
        recovery.disk = &half;
        open_session(arguments.at(1), recovery)->save(arguments.at(1));
        return false;
    }
    recovery.folder = arguments.at(1);
    recovery.interval = 2000;
    if (mode == "hold") {
        const auto session = open_session(arguments.at(3), recovery);
        report(arguments.at(2), "open");
        wait_for_the_end();
    }
    core::Session session({}, "", recovery);
    RandomWork work(static_cast<unsigned>(std::stoul(arguments.at(3))));
    while (true) {
        report(arguments.at(2), work.step(session));
        session.tick();
        std::this_thread::sleep_for(std::chrono::milliseconds(4));
    }
}

} // namespace

#ifdef _WIN32
int wmain(int count, wchar_t **texts) {
#else
int main(int count, char **texts) {
#endif
    try {
        std::vector<std::string> arguments;
        for (int i = 1; i < count; ++i)
            arguments.push_back(disk::utf8(texts[i]));
        if (run(arguments))
            return 0;
    } catch (const std::exception &problem) {
        std::cerr << "crash_child: " << problem.what() << "\n";
    }
    return 1;
}
