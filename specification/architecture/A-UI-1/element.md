---
id: A-UI-1
title: Qt desktop shell
status: active
version: pending
rev: 15
page: ARCH.1
slot: elements
order: 23
level: container
realizes: [F-TYPE-1, F-TYPE-3, F-TYPE-5, F-VIEW-5, F-APP-5, F-APP-3, F-LIB-3]
hash: fc7e7cb1d4fe
refs: [A-API-1, A-REND-1]
---

P1: provides: application window — start screen, workspaces, panels, dialogs and the 12 shell regions
P2: provides: tools as interaction — select, preview, commit; each turned into commands
P3: provides: platform services — credential store, HTTPS transport, file dialogs and shortcuts
P4: provides: stable object names for every control, for tests and screen readers
P5: provides: 3D view controls — the view cube or axis widget with the row of icon buttons under it (switch, Pan, Orbit, projection, display mode), keys and gestures for the camera, and selection by click and box
P6: provides: sketch drawing and editing — the sketch bar, tools, typed sizes, hint bar messages and the lost-face banner, turned into sketch commands
P7: provides: parameters panel and `=name` value fields, settings (theme, interface scale, units, repository of tester reports) and the report form with its token handling
P8: provides: modes of the workspace — each mode (the open sketch, the parameters panel, and those that later issues add) says for itself what the hint bar and the properties panel show, which bar it has, what Esc does for it and what it adds to the search and the menus; the window asks the registered modes and names none of them
P9: provides: cards at the model — the conflict card of a rule that cannot hold, the repair card of a step with a lost or likely reference, the strip above the 3D view that says which step could not be built, and the label of the bottom view; each is placed beside what it talks about, leaves the camera free and answers to the keyboard
U1: uses A-API-1 — commands, events and queries
U2: uses A-REND-1 — the viewport and off-screen pictures
K1: The shell MUST reach the core only through the C interface; it MUST NOT include a core or kernel header
K2: The user-interface thread MUST NOT wait for a rebuild, a simulation, an export or the network
K3: The shell MUST work without a network and MUST NOT send anything without the user asking
K4: Every user-visible string MUST be translatable, and every control MUST have an object name and an accessible name
K5: Qt MUST be linked dynamically, using only modules available under the LGPL
K6: A result of work that the shell has started on a thread of its own MUST be shown only when no newer request has been made since and it still belongs to what is on screen; no widget MUST be touched from that thread
