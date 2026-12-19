---
id: F-VIEW-1.CR-6
target: F-VIEW-1
kind: revision
version: 0.9.0
date: 2026-12-19
issue: "#269"
summary: "SRC-41 (#269): names for parts and sketches (F-APP-6); a polygon keeps its sides as a property and typed fields are plain (F-SKT-2 C6 C7 AC8 AC9); sideways scroll pans, plain drag orbits, Option+drag pans, Shift+drag boxes (F-VIEW-1 C6 C11 AC6 AC16)"
from: 2cbfcb3385fc
to: 1ab1427687ab
---

## Clauses

@ meta.source
- [SRC-38, SRC-15#p18, SRC-15#p25, SRC-16#p5, SRC-16#p6, SRC-16#p34, SRC-20#p13, SRC-34, SRC-35, SRC-36]
+ [SRC-41, SRC-38, SRC-15#p18, SRC-15#p25, SRC-16#p5, SRC-16#p6, SRC-16#p34, SRC-20#p13, SRC-34, SRC-35, SRC-36]
@ C6 edit
~ Scrolling{+ up and down+} zooms by default, as in most [-applications;-]{+applications, and scrolling sideways pans;+} orbiting and panning are{+ also+} reached with a modifier key, on a mouse wheel and on a [-trackpad.-]{+trackpad (SRC-41).+} Must.
@ C11 insert after C6
+ Dragging on the view with the left button turns it, and the same drag with a modifier key moves it sideways, as members expect from other 3D tools (SRC-41). Must.
@ AC6 edit
~ With no key held, scrolling{+ up or down+} on a mouse wheel or a trackpad zooms at the [-pointer;-]{+pointer, and a two-finger drag sideways on a trackpad pans;+} with Option (Alt on Windows and Linux) [-it-]{+scrolling+} orbits; with Control it pans [-(SRC-34)-]{+(SRC-34, SRC-41)+} (UC-1).
@ AC16 insert after AC7
+ A left drag that starts on empty space turns the view, an Option (Alt) + left drag moves it sideways, and a Shift + left drag draws a selection box; a click without a drag selects as before (SRC-41) (UC-1).

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -11 +11,3 @@
 **A grid on the ground (SRC-38).** Without a reference, a newcomer cannot tell whether a sketch is the size of a coin or of a table. A light grid on the ground plane, spaced in the project's units, gives that at a glance. Like the other newcomer aids it is on at first and can be turned off.
+
+**Drag to orbit, sideways to pan (SRC-41).** Testers expected a plain drag on the view to turn it and Option + drag to move it, as in other 3D tools, and a sideways two-finger drag on a trackpad to move the view while up and down zooms. The selection box, which a plain drag drew before, moves to Shift + drag. The developer chose to try this and decide further with testers' feedback, so the box gesture is provisional.
```
