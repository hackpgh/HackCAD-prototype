// macOS: a layer for Metal behind everything else in the widget's view.
#include "native_window.h"

#include <QGuiApplication>

#import <AppKit/AppKit.h>
#import <QuartzCore/QuartzCore.h>

bool hasNativeWindows() { return QGuiApplication::platformName() == QLatin1String("cocoa"); }

render::Window nativeWindow(const QWidget &widget) {
    NSView *view = reinterpret_cast<NSView *>(widget.winId());
    view.wantsLayer = YES;
    CAMetalLayer *layer = [CAMetalLayer layer];
    layer.zPosition = -1; // buttons over the model have views of their own
    [view.layer addSublayer:layer]; // which keeps it alive
    const render::Window window{render::Window::Sort::metal_layer, nullptr, reinterpret_cast<std::uintptr_t>(layer)};
    fitNativeWindow(window, widget);
    return window;
}

void fitNativeWindow(const render::Window &window, const QWidget &widget) {
    CAMetalLayer *layer = reinterpret_cast<CAMetalLayer *>(window.handle);
    [CATransaction begin];
    [CATransaction setDisableActions:YES]; // or the size would change with an animation
    layer.frame = CGRectMake(0, 0, widget.width(), widget.height());
    layer.contentsScale = widget.devicePixelRatio();
    [CATransaction commit];
}

void releaseNativeWindow(const render::Window &window) {
    [reinterpret_cast<CAMetalLayer *>(window.handle) removeFromSuperlayer];
}
