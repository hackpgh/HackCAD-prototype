---
id: DLG-SHELL-03
title: Settings
status: active
version: 0.17.4
rev: 11
maturity: draft
area: SHELL
serves: [F-APP-5, F-TYPE-4 (E3), F-VIEW-1 (E2 E7), F-APP-3 (E5), F-LIB-3 (E8), F-CAM-3 (E9)]
satisfies: [F-APP-5.AC5, F-TYPE-4.AC3, F-VIEW-1.AC6, F-VIEW-1.AC16, F-VIEW-1.AC19]
over: SCR-SHELL-02
source: [SRC-45, SRC-42, SRC-41, SRC-16#p3, SRC-16#p10, SRC-16#p11, SRC-16#p35, SRC-15#p58, SRC-34]
hash: 3a3aeb9cbe4f
pins: [definition@0.12.4, design@0.17.4]
refs: [DLG-HELP-02, SCR-CAM-06, SCR-SHELL-06]
---

E1: Page "Appearance": "Theme" (System, Light, Dark, High contrast), "Interface scale" (100 % to 200 % in steps of 25 %), "Language" (English and each language that has a file, each by its own name; enabled with English alone, its tip saying where translation files go) | the member's settings | theme and scale show at once; a language shows in what opens from then on, and the windows open now change at the next start, which the line under it says
E2: Page "Navigation": "SketchUp style" / "Fusion style" | the member's settings | a picture shows the mouse buttons for each; below them, a table "Mouse and trackpad" lists, the same in both styles, what a left drag (Orbit), Option (Alt) + left drag (Pan), Shift + left drag (Select with a box), scrolling up and down (Zoom at the pointer), scrolling sideways (Pan), Option (Alt) + scrolling (Orbit), Control + scrolling (Pan) and a pinch (Zoom at the pointer) do (SCR-SHELL-06.I5, SCR-SHELL-06.I8, SCR-SHELL-06.I9, SCR-SHELL-06.I16); on macOS a last line says "If macOS Zoom is set to use Control with scrolling, macOS takes that gesture first. Change it in System Settings › Accessibility › Zoom, or pan with the Pan button."
E3: Page "Learning": "Guided mode" switch, "Show pictures on the toolbar" switch, "Reset hints" button | the member's settings | —
E4: Page "Files": "Space folder", "Member profile folder" with "Choose…" | the computer's settings | where shared profiles, libraries and member settings live
E5: Page "Tester reports" | DLG-HELP-02 | —
E6: Page "Network": "Check for updates" switch | the member's settings | off at first; under it "When HackCAD starts, it asks GitHub for the newest version. It sends only its own version and the kind of system"; a line says "HackCAD sends nothing unless you ask it to"
E7: Checkbox "Bring a chosen step into view" on page "Navigation", under the table "Mouse and trackpad" | the member's setting | checked at first; below it the line "When you choose a step, the view moves to it without zooming in. Shift+F does it any time."; unchecked, choosing a step leaves the view where it is
E8: Checkbox "Ask for approval" on page "Files", under "Space folder" | the space library's setting, the same for everyone in the space | not checked at first; below it the line "New parts, templates and samples wait until an admin approves them. This applies to everyone who uses this space folder."; for who may not change it, shown as it is set and disabled, its tip saying "Only an admin of the space library can change this"; disabled without a space folder, its tip saying "Choose a space folder first", until the folder has answered ("The space folder has not answered yet") and while it cannot be reached ("The space folder can't be reached"); a change that is refused is taken back, with the reason in a line below; command search leads to it, or to "Space folder" while it is disabled
E9: Page "Tool library" | the space library and the member's own | the line "The bits for machining: which ones are in the drawers, their sizes, and how fast they cut." and the button "Open the tool library", which opens SCR-CAM-06; command search leads to it
S1: state folder unreachable: → amber "Can't reach ‹folder›. Using this computer's copy until it's back"
S2: state language incomplete: → "‹language› is ‹n› % translated; the rest shows in English"
S3: state space folder unreachable, on page "Files": → amber "Can't reach ‹folder›. Using the built-in project types"
S4: state faulty project type file, on page "Files": → amber "‹file› is not used. ‹reason›", one line for each file
S5: state newer version found, on page "Network": → "HackCAD ‹version› is out" and a button "Open the release page", which opens the release page in the system's browser only when clicked
I1: entry: the app menu ▸ Settings on macOS, File ▸ Settings elsewhere, or a setting found with command search
I2: changes apply at once; there is no Save button
A1: every page can be reached with the arrow keys from the page list; at 200 % the dialog scrolls rather than cutting anything off
