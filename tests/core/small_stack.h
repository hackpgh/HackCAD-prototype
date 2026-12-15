// Runs work on a thread with a small stack, as the threads of iPadOS and Windows have.
#pragma once

#include <functional>

// Runs `work` on a thread with a stack of 512 KB and waits for it. Recursion without a limit ends the program here on
// every system, also where the main thread has room for it.
void on_small_stack(const std::function<void()> &work);
