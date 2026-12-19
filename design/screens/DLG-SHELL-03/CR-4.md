---
id: DLG-SHELL-03.CR-4
target: DLG-SHELL-03
kind: revision
version: 0.14.0
date: 2026-12-19
issue: "#269"
summary: "SRC-41 (#269): rename in place by double-click in the model tree and Sketches tab, Name field in Properties, Enter or Edit sketch opens (UC-MODEL-13, SCR-MODEL-01, SCR-SKETCH-06, SCR-SKETCH-02, SCR-SKETCH-01); polygon section and plain typed fields (SCR-SKETCH-02 E8, SCR-SKETCH-01 E4 E16 I20); drag orbits, Option+drag pans, Shift+drag boxes, sideways scroll pans (SCR-SHELL-06, DLG-SHELL-03, UC-SHELL-04)"
pins: [definition@0.9.0]
from: 99c58365aa92
to: 555373c63810
---

## Clauses

@ meta.satisfies
- [F-APP-5.AC5, F-TYPE-4.AC3, F-VIEW-1.AC6]
+ [F-APP-5.AC5, F-TYPE-4.AC3, F-VIEW-1.AC6, F-VIEW-1.AC16]
@ meta.source
- [SRC-16#p3, SRC-16#p10, SRC-16#p11, SRC-16#p35, SRC-15#p58, SRC-34]
+ [SRC-41, SRC-16#p3, SRC-16#p10, SRC-16#p11, SRC-16#p35, SRC-15#p58, SRC-34]
@ E2 edit
~ Page "Navigation": "SketchUp style" / "Fusion style" | the member's settings | a picture shows the mouse buttons for each; below them, a table [-"Scroll-]{+"Mouse+} and trackpad" [-lists-]{+lists, the same in both styles,+} what [-plain scrolling, Option (Alt) + scrolling, Control + scrolling, -]a [-pinch-]{+left+} [-and-]{+drag (Orbit),+} Option (Alt) + left drag [-do-]{+(Pan),+} [-(SCR-SHELL-06.I8,-]{+Shift+} [-SCR-SHELL-06.I9),-]{++ left drag (Select with a box), scrolling up and down (Zoom at+} the [-same-]{+pointer),+} [-in-]{+scrolling+} [-both-]{+sideways+} [-styles;-]{+(Pan), Option (Alt) + scrolling (Orbit), Control + scrolling (Pan) and a pinch (Zoom at the pointer) do (SCR-SHELL-06.I5, SCR-SHELL-06.I8, SCR-SHELL-06.I9, SCR-SHELL-06.I16);+} on macOS a last line says "If macOS Zoom is set to use Control with scrolling, macOS takes that gesture first. Change it in System Settings › Accessibility › Zoom, or pan with the Pan button."

## Files

(none)
