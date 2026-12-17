---
id: R-TYPE-016
title: Readable toolbar text
status: active
version: 0.8.3
rev: 1
page: REQ.TYPE
slot: reqs
order: 16
source: [F-APP-5.AC7, F-APP-5.C8, SRC-34]
constrained_by: [A-UI-1]
design: [UXR-SHELL-004.C1, UXR-SHELL-004.C7, SCR-SHELL-05.A4]
requires: [R-TYPE-006]
hash: 9968ff6decad
refs: [A-UI-1]
pins: [specification@0.10.15]
---

C1: A-UI-1 MUST draw the names on the toolbar's tool buttons, tool-set segments, group headers and "More ▾" at the application's standard font size, the system's standard control size, or larger, at every device pixel ratio.
C2: A-UI-1 MUST set text sizes in points derived from the application font, and MUST NOT set a pixel size for any text on the toolbar or on picture cards.
C3: A-UI-1 MUST draw a tool's description on a picture card or hover card 1.5 pt smaller than the application font and never smaller than 11 pt on macOS or 8 pt on Windows and Linux.
C4: A-UI-1 MUST draw the name of a tool that cannot be used with the selection in the theme's secondary text colour, with a contrast of at least 4.5:1 against the toolbar in every theme, never in the disabled text colour, and without a hover highlight.
C5: A-UI-1 MUST size the toolbar's height from its font, so that no name is cut off at any font size or interface scale.
V1: A tool name is smaller than the push buttons' text, or the name of an unusable tool falls below 4.5:1.
