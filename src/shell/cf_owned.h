// A CoreFoundation object that is released at the end, for the code that talks to the Security framework of macOS.
#pragma once

#include <CoreFoundation/CoreFoundation.h>

/** Owns one reference to a CoreFoundation object. */
template <typename T> struct Owned {
    T object = nullptr;
    ~Owned() {
        if (object)
            CFRelease(object);
    }
    Owned() = default;
    explicit Owned(T made) : object(made) {}
    Owned(const Owned &) = delete;
    Owned &operator=(const Owned &) = delete;
    Owned(Owned &&other) noexcept : object(other.object) { other.object = nullptr; }
    Owned &operator=(Owned &&) = delete;
};
