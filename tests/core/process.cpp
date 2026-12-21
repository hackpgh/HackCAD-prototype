#include "process.h"

#include "core/disk.h"

#include <stdexcept>
#include <thread>

#ifdef _WIN32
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

std::optional<int> Process::ended(std::chrono::milliseconds limit) {
#ifdef _WIN32
    std::optional<int> result;
    DWORD code = 0;
    if (WaitForSingleObject(handle_, static_cast<DWORD>(limit.count())) == WAIT_OBJECT_0 && GetExitCodeProcess(handle_, &code))
        result = code < 0x80000000u ? static_cast<int>(code) : -1; // 0xC0000005 and its like are crashes
    kill();
    return result;
#else
    const auto last = std::chrono::steady_clock::now() + limit;
    int state = 0;
    while (id_ && std::chrono::steady_clock::now() < last) {
        if (waitpid(id_, &state, WNOHANG) == id_) {
            id_ = 0;
            return WIFEXITED(state) ? WEXITSTATUS(state) : -1;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    kill();
    return std::nullopt;
#endif
}
