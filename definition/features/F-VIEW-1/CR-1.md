---
id: F-VIEW-1.CR-1
target: F-VIEW-1
kind: revision
version: 0.4.0
date: 2026-12-14
summary: "SRC-34 (developer prompt 2026-12-14): free rotation to any orientation (C5, AC5, AC8, UC-3), scroll zooms with modifiers to orbit and pan (C6, AC6), navigation without a middle button (C7, AC7)"
from: e511577f7d69
to: 0064b2620cca
---

## Clauses

@ meta.source
- [SRC-15#p18, SRC-15#p25, SRC-16#p5, SRC-16#p6, SRC-16#p34, SRC-20#p13]
+ [SRC-15#p18, SRC-15#p25, SRC-16#p5, SRC-16#p6, SRC-16#p34, SRC-20#p13, SRC-34]
@ C5 insert after C4
+ A member can turn the model freely to any orientation, tilted or upside down, to inspect a complex part, and get back to an upright standard view in one action. Must.
@ C6 insert after C5
+ Scrolling zooms by default, as in most applications; orbiting and panning are reached with a modifier key, on a mouse wheel and on a trackpad. Must.
@ C7 insert after C6
+ Orbiting and panning work without a middle mouse button, on a trackpad or a two-button mouse. Must.
@ AC5 insert after AC4
+ A part can be turned so that its top faces down and its horizon tilts, and one action brings back an upright standard view (SRC-34) (UC-3).
@ AC6 insert after AC5
+ With no key held, scrolling on a mouse wheel or a trackpad zooms at the pointer; with Option (Alt on Windows and Linux) it orbits; with Control it pans (SRC-34) (UC-1).
@ AC7 insert after AC6
+ On a Mac trackpad, and with a mouse that has no middle button, a member can orbit and pan the view without any middle click (SRC-34) (UC-1).
@ AC8 insert after AC7
+ The member's choice between the view cube and the free-rotation widget is the same in every project they open (SRC-34) (UC-3).

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Done when.** Each standard view is one action away; the highlighted thing is the thing selected; the bottom view carries its label, marker and ghosts; and orbiting a typical part runs at 60 frames per second on the hardware floor.
+
+**Free rotation and navigation without a middle button (SRC-34).** The standard views and the upright orbit suit most work, but a complex part sometimes has to be turned over like an object in the hand. A free-rotation widget lets the member tilt and turn the model to any orientation, and one action brings back an upright standard view. Scrolling zooms, as members expect from other applications; a modifier key turns scrolling into orbiting or panning, so a trackpad or a mouse without a middle button can do everything a three-button mouse can.
--- /dev/null
+++ b/usecases/UC-3.md
@@ -0,0 +1,10 @@
+---
+id: UC-3
+title: Inspect a complex part from an odd angle
+---
+
+**Actor:** Member working on a part with features on many sides, such as an enclosure with bosses inside and clips underneath. **Precondition:** A project with such a body is open.
+
+**Goal:** Look at the part from a direction no standard view gives, tilting or turning it over as if holding it in the hand, then go back to working upright.
+
+**Outcome:** The member has seen the hidden features from the angle they needed, and the view is upright again on a standard view.
```
