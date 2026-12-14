**Context.** The desktop app needs model trees, tables, docking panels, dialogs and shortcuts on Windows, macOS and Linux, around a 3D view drawn by our own renderer. The feasibility review compared seven ways to build it and recommended Qt, with a native webview as runner-up and a one-week trial of both in the first iteration (SRC-17#p5-6, SRC-17#p11).

**Decision.** The desktop shell is Qt 6 Widgets in C++, under the LGPL. The developer settled this on 2026-12-14 (plan section 0, DEC-1), so the trial is not run.

**Consequences.** Standard widgets cover almost the whole interface, there is one vendor and no npm, and a Qt window hands its native handle to the renderer. In return the app carries Qt's size and licence duties: Qt is linked dynamically and only LGPL modules are used. Interface work may be slower than with web pages (SRC-15#p62). The shell stays thin, so changing the toolkit later costs interface work only (SRC-17#p11). Qt is not used in the iPad or web versions.
