#include "small_stack.h"

#include <cstddef>
#include <stdexcept>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <pthread.h>
#endif

namespace {

constexpr std::size_t STACK = 512 * 1024;

void call(void *work) { (*static_cast<const std::function<void()> *>(work))(); }

} // namespace

void on_small_stack(const std::function<void()> &work) {
    void *argument = const_cast<std::function<void()> *>(&work);
#ifdef _WIN32
    const auto start = [](void *given) -> DWORD {
        call(given);
        return 0;
    };
    const auto thread = CreateThread(nullptr, STACK, start, argument, STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr);
    if (!thread)
        throw std::runtime_error("could not start a thread");
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
#else
    const auto start = [](void *given) -> void * {
        call(given);
        return nullptr;
    };
    pthread_attr_t attributes;
    pthread_t thread;
    if (pthread_attr_init(&attributes) || pthread_attr_setstacksize(&attributes, STACK) ||
        pthread_create(&thread, &attributes, start, argument))
        throw std::runtime_error("could not start a thread with a small stack");
    pthread_attr_destroy(&attributes);
    pthread_join(thread, nullptr);
#endif
}
