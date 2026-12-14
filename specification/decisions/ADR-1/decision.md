---
id: ADR-1
title: Qt is the desktop shell
status: active
version: 0.2.0
rev: 0
page: ARCH.3
slot: decisions
order: 1
hash: 48193cbb5db4
---

D1: The desktop shell is built with Qt 6 Widgets in C++, linked dynamically under the LGPL
O1: rejected: native webview (Positron, WKWebView) — faster interface changes, but mixing a native 3D surface with a webview is awkward on every OS
O2: rejected: Electron — cannot run on iPad, brings hundreds of npm packages and ships a whole browser per app
O3: rejected: Slint, Avalonia and Flutter — too few CAD-grade widgets, a .NET runtime on every target, or a third language
O4: rejected: a separate native interface per OS — too much work for the full app; right only for the small iPad slices
C1: The shell MUST stay replaceable: no geometry, parameter or file rule is written in Qt code
C2: Only Qt modules available under the LGPL may be used
