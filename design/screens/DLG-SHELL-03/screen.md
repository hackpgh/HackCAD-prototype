---
id: DLG-SHELL-03
title: Settings
status: active
version: 0.4.4
rev: 2
maturity: draft
area: SHELL
serves: [F-APP-5, F-TYPE-4 (E3), F-VIEW-1 (E2), F-APP-3 (E5)]
satisfies: [F-APP-5.AC5, F-TYPE-4.AC3]
over: SCR-SHELL-02
source: [SRC-16#p3, SRC-16#p10, SRC-16#p11, SRC-16#p35, SRC-15#p58]
hash: 4f8ecff6e6ea
pins: [definition@0.3.0]
refs: [DLG-HELP-02]
---

E1: Page "Appearance": "Theme" (System, Light, Dark, High contrast), "Interface scale" (100 % to 200 % in steps of 25 %), "Language" | the member's settings | a change shows at once
E2: Page "Navigation": "SketchUp style" / "Fusion style" | the member's settings | a picture shows the mouse buttons for each
E3: Page "Learning": "Guided mode" switch, "Show pictures on the toolbar" switch, "Reset hints" button | the member's settings | —
E4: Page "Files": "Space folder", "Member profile folder" with "Choose…" | the computer's settings | where shared profiles, libraries and member settings live
E5: Page "Tester reports" | DLG-HELP-02 | —
E6: Page "Network": "Check for updates" switch | the member's settings | off at first; a line says "HackCAD sends nothing unless you ask it to"
S1: state folder unreachable: → amber "Can't reach ‹folder›. Using this computer's copy until it's back"
S2: state language incomplete: → "‹language› is ‹n› % translated; the rest shows in English"
S3: state space folder unreachable, on page "Files": → amber "Can't reach ‹folder›. Using the built-in project types"
S4: state faulty project type file, on page "Files": → amber "‹file› is not used. ‹reason›", one line for each file
I1: entry: the app menu ▸ Settings on macOS, File ▸ Settings elsewhere, or a setting found with command search
I2: changes apply at once; there is no Save button
A1: every page can be reached with the arrow keys from the page list; at 200 % the dialog scrolls rather than cutting anything off
