---
id: F-VIEW-1.CR-2
target: F-VIEW-1
kind: clarification
version: 0.4.1
date: 2026-12-15
issue: "#168"
summary: "audit (#168): F-VIEW-1 cites SRC-35 and SRC-36, gains the icon row (C8, AC9-AC12) as built; smoothness and typical part replaced by 60 fps at 500,000 triangles; F-APP-5 AC5 gets the 1280 x 800 window; F-HIST-5 C2 and C4 get 150 ms and 1 second"
from: 0064b2620cca
to: c081c4b3e1e6
---

## Clauses

@ meta.source
- [SRC-15#p18, SRC-15#p25, SRC-16#p5, SRC-16#p6, SRC-16#p34, SRC-20#p13, SRC-34]
+ [SRC-15#p18, SRC-15#p25, SRC-16#p5, SRC-16#p6, SRC-16#p34, SRC-20#p13, SRC-34, SRC-35, SRC-36]
@ C1 edit
~ The model is shown in 3D and can be orbited, panned and zoomed [-smoothly-]{+at 60 frames per second on the hardware floor+} (VW-1). Must.
@ C8 insert after C7
+ Under the view cube or the axis widget, a row of four icon buttons without words switches between the two widgets, turns Pan on, turns Orbit on, and switches between perspective and orthographic. Each has a tooltip that says what a click does and its key or gesture. Must.
@ AC4 edit
~ Orbiting a [-typical-]{+model+} [-part-]{+of 500,000 triangles+} stays at 60 frames per second on the hardware floor (UC-1).
@ AC9 insert after AC8
+ The four icon buttons stand in one row below the cube or the axis widget, in the order switch, Pan, Orbit, projection, each 24 by 24 px at 100 % scale, and the row stays inside the viewport at every interface scale and in the smallest window (SRC-35) (UC-1).
@ AC10 insert after AC9
+ With Pan on, a left drag pans and selects nothing; with Orbit on, a left drag orbits and selects nothing; clicking the button again or pressing Esc ends the mode (SRC-34, SRC-35) (UC-1).
@ AC11 insert after AC10
+ The projection icon is a floor grid whose lines run together in the distance in perspective and are a flat, even grid in orthographic, and it is still readable at 16 px (SRC-36) (UC-1).
@ AC12 insert after AC11
+ Resting the pointer on an icon, or reaching it with the keyboard, shows a tooltip in plain words that names what a click does and its key; a key that does something else at that moment, such as O while a sketch is open, is left out (SRC-35, SRC-36) (UC-1).

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,6 +2,8 @@
 
-**Change.** The model is shown in 3D and turns, slides and zooms smoothly. One action goes to front, top, right, back, bottom, left or isometric, and the view can be perspective or orthographic. Whatever is under the pointer lights up before it is clicked, so members always know what they are about to select. Looking from below is labelled "Bottom (flipped on X)", with a marker for the front and back edges. The features on the top show through as faint ghosts, so a recess lands where it should.
+**Change.** The model is shown in 3D and turns, slides and zooms. One action goes to front, top, right, back, bottom, left or isometric, and the view can be perspective or orthographic. Whatever is under the pointer lights up before it is clicked, so members always know what they are about to select. Looking from below is labelled "Bottom (flipped on X)", with a marker for the front and back edges. The features on the top show through as faint ghosts, so a recess lands where it should.
 
-**Done when.** Each standard view is one action away; the highlighted thing is the thing selected; the bottom view carries its label, marker and ghosts; and orbiting a typical part runs at 60 frames per second on the hardware floor.
+**Done when.** Each standard view is one action away; the highlighted thing is the thing selected; the bottom view carries its label, marker and ghosts; and orbiting a model of 500,000 triangles runs at 60 frames per second on the hardware floor.
 
 **Free rotation and navigation without a middle button (SRC-34).** The standard views and the upright orbit suit most work, but a complex part sometimes has to be turned over like an object in the hand. A free-rotation widget lets the member tilt and turn the model to any orientation, and one action brings back an upright standard view. Scrolling zooms, as members expect from other applications; a modifier key turns scrolling into orbiting or panning, so a trackpad or a mouse without a middle button can do everything a three-button mouse can.
+
+**View buttons as icons (SRC-35, SRC-36).** Words on the view buttons were large and distracting, so four small icon buttons sit under the cube or the axis widget: the switch between the two, Pan, Orbit and the projection. Pan and Orbit let a left drag move the view where there is no middle button. The projection icon is a floor grid, because a box drawn two ways looked too alike; its lines run together in perspective and stay parallel in orthographic. Tooltips in plain words say what each does and which key does the same.
```
