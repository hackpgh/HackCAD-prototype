---
id: A-UI-1
title: Qt desktop shell
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 23
level: container
realizes: [F-TYPE-1, F-TYPE-3, F-TYPE-5, F-VIEW-5, F-APP-5, F-APP-3, F-LIB-3]
hash: 5fbc3dee0423
---

P1: provides: application window — start screen, workspaces, panels, dialogs and the 12 shell regions
P2: provides: tools as interaction — select, preview, commit; each turned into commands
P3: provides: platform services — credential store, HTTPS transport, file dialogs and shortcuts
P4: provides: stable object names for every control, for tests and screen readers
U1: uses A-API-1 — commands, events and queries
U2: uses A-REND-1 — the viewport and off-screen pictures
K1: The shell MUST reach the core only through the C interface; it MUST NOT include a core or kernel header
K2: The user-interface thread MUST NOT wait for a rebuild, a simulation, an export or the network
K3: The shell MUST work without a network and MUST NOT send anything without the user asking
K4: Every user-visible string MUST be translatable, and every control MUST have an object name and an accessible name
K5: Qt MUST be linked dynamically, using only modules available under the LGPL
