---
id: F-VIEW-1.CR-3
target: F-VIEW-1
kind: correction
version: 0.4.2
date: 2026-12-15
issue: "#168"
summary: "audit (#168): F-VIEW-1 names no control: C8 and AC9-AC12 retired for C9, AC13, AC14 (little room, says what each does)"
from: c081c4b3e1e6
to: c923c14450fb
---

## Clauses

@ C9 insert after C7
+ The controls of the view take up as little of it as possible, and a member can find out what each does without trying it. Must.
@ AC13 insert after AC8
+ At a window of 1280 × 800 and 100 % scale, the view controls cover no more than 10 % of the view's width and 5 % of its height (SRC-35) (UC-1).
@ AC14 insert after AC13
+ Each view control tells in plain words what it does and its shortcut, when the pointer rests on it and when the keyboard reaches it, before it is used (SRC-35, SRC-36) (UC-1).
@ C8 delete
- Under the view cube or the axis widget, a row of four icon buttons without words switches between the two widgets, turns Pan on, turns Orbit on, and switches between perspective and orthographic. Each has a tooltip that says what a click does and its key or gesture. Must.
@ AC9 delete
- The four icon buttons stand in one row below the cube or the axis widget, in the order switch, Pan, Orbit, projection, each 24 by 24 px at 100 % scale, and the row stays inside the viewport at every interface scale and in the smallest window (SRC-35) (UC-1).
@ AC10 delete
- With Pan on, a left drag pans and selects nothing; with Orbit on, a left drag orbits and selects nothing; clicking the button again or pressing Esc ends the mode (SRC-34, SRC-35) (UC-1).
@ AC11 delete
- The projection icon is a floor grid whose lines run together in the distance in perspective and are a flat, even grid in orthographic, and it is still readable at 16 px (SRC-36) (UC-1).
@ AC12 delete
- Resting the pointer on an icon, or reaching it with the keyboard, shows a tooltip in plain words that names what a click does and its key; a key that does something else at that moment, such as O while a sketch is open, is left out (SRC-35, SRC-36) (UC-1).

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -8,2 +8,2 @@
 
-**View buttons as icons (SRC-35, SRC-36).** Words on the view buttons were large and distracting, so four small icon buttons sit under the cube or the axis widget: the switch between the two, Pan, Orbit and the projection. Pan and Orbit let a left drag move the view where there is no middle button. The projection icon is a floor grid, because a box drawn two ways looked too alike; its lines run together in perspective and stay parallel in orthographic. Tooltips in plain words say what each does and which key does the same.
+**View controls (SRC-35, SRC-36).** Words on the view controls were large and distracting, so they take little room; but a picture alone does not explain itself to a beginner, so each one says in plain words what it does.
```
