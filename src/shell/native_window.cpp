// Windows and Linux; macOS has native_window.mm.
#include "native_window.h"

#include <QGuiApplication>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#if QT_CONFIG(xcb)
#include <QtGui/qguiapplication_platform.h>
#endif

#ifdef Q_OS_WIN

bool hasNativeWindows() { return QGuiApplication::platformName() == QLatin1String("windows"); }

render::Window nativeWindow(const QWidget &widget) {
    return {render::Window::Sort::win32, GetModuleHandleW(nullptr), static_cast<std::uintptr_t>(widget.winId())};
}

#elif QT_CONFIG(xcb)

namespace {

/** The connection to the X server, or null when Qt uses something else. */
void *x11Display() {
    const auto *x11 = qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
    return x11 ? x11->display() : nullptr;
}

} // namespace

bool hasNativeWindows() { return x11Display() != nullptr; }

render::Window nativeWindow(const QWidget &widget) {
    return {render::Window::Sort::xlib, x11Display(), static_cast<std::uintptr_t>(widget.winId())};
}

#else

bool hasNativeWindows() { return false; }

render::Window nativeWindow(const QWidget &) { return {}; }

#endif

void fitNativeWindow(const render::Window &, const QWidget &) {}

void releaseNativeWindow(const render::Window &) {}
