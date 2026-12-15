// Runs a program beside the test and ends it without warning.
#pragma once

#include <string>
#include <vector>

class Process {
  public:
    // Starts a program; arguments are UTF-8 and have no quotation marks in them.
    Process(const std::string &program, const std::vector<std::string> &arguments);
    // Kills it if it still runs.
    ~Process();
    Process(const Process &) = delete;
    Process &operator=(const Process &) = delete;

    // Ends it as a crash would: none of its code runs any more.
    void kill();

    // Whether this system can start a program at all; WebAssembly cannot (R-APP-908).
    static constexpr bool supported() {
#ifdef __EMSCRIPTEN__
        return false;
#else
        return true;
#endif
    }

  private:
#ifdef _WIN32
    void *handle_ = nullptr;
#else
    int id_ = 0;
#endif
};
