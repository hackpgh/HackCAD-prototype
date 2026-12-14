#include "process.h"

#include "core/disk.h"

#include <stdexcept>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <csignal>
#include <spawn.h>
#include <sys/wait.h>

extern char **environ;
#endif

Process::Process(const std::string &program, const std::vector<std::string> &arguments) {
#ifdef _WIN32
    std::wstring line = L"\"" + disk::native(program).wstring() + L"\"";
    for (const auto &argument : arguments)
        line += L" \"" + disk::native(argument).wstring() + L"\"";
    STARTUPINFOW start{};
    start.cb = sizeof start;
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(nullptr, line.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &start,
                        &process))
        throw std::runtime_error("could not start " + program);
    CloseHandle(process.hThread);
    handle_ = process.hProcess;
#else
    std::vector<std::string> texts{program};
    texts.insert(texts.end(), arguments.begin(), arguments.end());
    std::vector<char *> list;
    for (auto &text : texts)
        list.push_back(text.data());
    list.push_back(nullptr);
    pid_t id = 0;
    if (posix_spawn(&id, program.c_str(), nullptr, nullptr, list.data(), environ))
        throw std::runtime_error("could not start " + program);
    id_ = id;
#endif
}

Process::~Process() { kill(); }

void Process::kill() {
#ifdef _WIN32
    if (handle_) {
        TerminateProcess(handle_, 1);
        WaitForSingleObject(handle_, INFINITE);
        CloseHandle(handle_);
    }
    handle_ = nullptr;
#else
    if (id_) {
        ::kill(id_, SIGKILL);
        waitpid(id_, nullptr, 0);
    }
    id_ = 0;
#endif
}
