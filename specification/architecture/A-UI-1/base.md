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
<!-- file: prose.md -->
The desktop app people see: one window with the workspace tabs, toolbar, model tree, library rail, properties panel, history bar, hint bar and status bar, all standard Qt 6 widgets around the viewport (SRC-16#p3-5, SRC-17#p6). It decides how things look and which command a click sends. It decides nothing about geometry, parameters or files.

The shell is thin on purpose. Every rule lives in the core, so that an iPad app or a different toolkit costs only user-interface work, and so that tests of the rules need no window (SRC-17#p7). What the shell shows comes from events and queries; which tools, shelves and units it offers comes from the type profile.

Things that belong to the operating system also live here: file dialogs, the credential store, the network connection used to send a problem report, key bindings, and display scaling. All text the user reads goes through Qt's translation system, and every control has an object name, which the acceptance scripts use to find it.
