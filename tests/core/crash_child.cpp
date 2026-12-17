// A program for the tests to kill: it works on a project and never closes it.
//
//   crash_child work <recovery folder> <report> <seed>   random changes; each ID goes into the report when it is done
//   crash_child hold <recovery folder> <report> <file>   opens a project, changes it and keeps it open
//   crash_child save <file> <report>                     stops in the middle of saving the project
#include "core/disk.h"
#include "core/session.h"

#include "commands.h"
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

void run(const std::vector<std::string> &arguments) {
    const auto &mode = arguments.at(0);
    core::Recovery recovery;
    if (mode == "save") {
        HalfDisk half;
        half.report_path = arguments.at(2);
        recovery.disk = &half;
        open_session(arguments.at(1), recovery)->save(arguments.at(1));
        return;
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
        run(arguments);
    } catch (const std::exception &problem) {
        std::cerr << "crash_child: " << problem.what() << "\n";
    }
    return 1;
}
