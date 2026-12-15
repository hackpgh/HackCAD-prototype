---
id: SCR-SHELL-06.CR-6
target: SCR-SHELL-06
kind: revision
version: 0.7.0
date: 2026-12-15
issue: "#163"
summary: "view buttons as one row of icons under the corner widget, with tooltips (SRC-35, #163)"
pins: [definition@0.4.0]
from: 26a7c402a731
to: d42642671732
---

## Clauses

@ meta.serves
- [F-VIEW-1 (E1 E2 E4 E5 E7 E8 E9 E10 S1 S4 S5 S6 I2 I3 I4 I5 I8 I9 I10 I11 I12 I13 A3), F-VIEW-2 (E3 I6), F-VIEW-6 (E6)]
+ [F-VIEW-1 (E1 E2 E4 E5 E7 E8 E9 E10 E11 S1 S4 S5 S6 I2 I3 I4 I5 I8 I9 I10 I11 I12 I13 I14 A3 A4), F-VIEW-2 (E3 I6), F-VIEW-6 (E6)]
@ meta.source
- [SRC-16#p5, SRC-16#p34, SRC-16#p35, SRC-15#p18, SRC-15#p25, SRC-15#p30, SRC-20#p13, SRC-26#p16, SRC-34]
+ [SRC-16#p5, SRC-16#p34, SRC-16#p35, SRC-15#p18, SRC-15#p25, SRC-15#p30, SRC-20#p13, SRC-26#p16, SRC-34, SRC-35]
@ E2 replace
- Projection button "Perspective" / "Orthographic" | the camera | below E9 and E10
+ Projection button, a box drawn in perspective or with parallel edges, whichever is on now | the camera | fourth in E11; tooltip "Perspective view. Click for orthographic (O)" or "Orthographic view. Click for perspective (O)"
@ E3 edit
~ Display mode [-button-]{+button, a box drawn in the current mode+} | the view | [-shows-]{+fifth and last in E11 once display modes exist; tooltip with+} the current mode's name; its menu lists "Shaded", "Shaded with edges", "Wireframe", [-"X-ray"-]{+"X-ray", the current one checked+}
@ E8 edit
~ Corner widget switch,[- a small button under E1 or E7-] showing the other [-one's-]{+widget's+} [-picture, "Show axes" or "Show view cube"-]{+picture+} | the member's setting |{+ first in E11; tooltip "Show axes: drag them to turn the model freely" or "Show view cube: click a side to look at it";+} one of E1 and E7 shows at a time; the choice follows the member to every project
@ E9 edit
~ [-"Pan"-]{+Pan+} [-button with-]{+button,+} a hand | the navigation mode | [-under-]{+second+} [-E8,-]{+in+} [-beside E10;-]{+E11;+} checked while [-on-]{+on; tooltip "Pan: drag to move the view (Control + scroll)"+}
@ E10 edit
~ [-"Orbit"-]{+Orbit+} [-button with-]{+button,+} turning arrows | the navigation mode | [-beside-]{+third+} [-E9;-]{+in E11;+} checked while {+on; tooltip "Orbit: drag to turn the view (Option + scroll)", with Alt +}on{+ Windows and Linux+}
@ E11 insert after E10
+ Icon row: E8, E9, E10 and E2 side by side in one row, pictures without words | - | directly under E1 or E7 and centred on it; each button 24 × 24 px at 100 %; no frame or background until it is pointed at, focused or on
@ I14 insert after I13
+ resting the pointer on a button of E11, or reaching it with Tab, shows its tooltip: what it does and its key or gesture; a key that means something else at the moment, as O in a sketch, is left out
@ A4 insert after A3
+ the buttons of E11 have names without seeing the pictures: "Show axes" or "Show view cube", "Pan", "Orbit", and "Perspective" or "Orthographic"; on and off differ by a frame as well as by colour

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -30,3 +30,3 @@
           HStack(spacing: 8) { Image("SCR-SHELL-06/axes.svg").resizable().frame(width: 84, height: 84).id("E7").ref("F-VIEW-1.AC5"); Callout(7) }
-          PushButton("Show view cube")
+          HStack(spacing: 2) { ToolButton("◧"); ToolButton("✋"); ToolButton("⟳"); ToolButton("⬚") }
         }
@@ -40,6 +40,5 @@
           HStack(spacing: 8) { Callout(1); Image("SCR-SHELL-06/cube.svg").resizable().frame(width: 78, height: 73).id("E1").ref("F-VIEW-1.AC1") }
-          HStack(spacing: 8) { Callout(8); PushButton("Show axes").id("E8").ref("F-VIEW-1.AC8") }
-          HStack(spacing: 4) { Callout(9); ToolButton("✋ Pan").id("E9").ref("F-VIEW-1.AC7"); ToolButton("⟳ Orbit").id("E10"); Callout(10) }
-          HStack(spacing: 8) { Callout(2); PushButton("Orthographic").id("E2") }
-          HStack(spacing: 8) { Callout(3); PushButton("Shaded with edges ▾").id("E3").ref("F-VIEW-2.AC2") }
+          HStack(spacing: 2) { ToolButton("✛").id("E8").ref("F-VIEW-1.AC8"); ToolButton("✋").id("E9").ref("F-VIEW-1.AC7"); ToolButton("⟳").id("E10"); ToolButton("⬚").id("E2"); ToolButton("◪").id("E3").ref("F-VIEW-2.AC2") }.id("E11")
+          HStack(spacing: 10) { Callout(8); Callout(9); Callout(10); Callout(2); Callout(3) }
+          Text("Pan: drag to move the view (Control + scroll)").font(.caption).padding(5).background(.surface).border(.separator).cornerRadius(3)
         }
--- a/prose.md
+++ b/prose.md
@@ -8,4 +8,6 @@
 
-macOS has no middle click on a trackpad, and many mice have none either. Two ways replace it. The Pan and Orbit buttons are visible and need no knowledge: while one is on, a left drag pans or orbits, so selection and box selection never clash with them, and Esc ends it. Option + left drag is the fast way, as Blender's "Emulate 3 Button Mouse" does with Alt: it behaves exactly like the middle button, so both navigation styles carry over. Control + click was not used because macOS treats it as a right click, and Shift + drag already adds to a box selection. On some Linux desktops the window manager takes Alt + drag to move windows; there the Pan and Orbit buttons still work.
+macOS has no middle click on a trackpad, and many mice have none either. Two ways replace it. The Pan and Orbit buttons are always in view and their tooltips explain them: while one is on, a left drag pans or orbits, so selection and box selection never clash with them, and Esc ends it. Option + left drag is the fast way, as Blender's "Emulate 3 Button Mouse" does with Alt: it behaves exactly like the middle button, so both navigation styles carry over. Control + click was not used because macOS treats it as a right click, and Shift + drag already adds to a box selection. On some Linux desktops the window manager takes Alt + drag to move windows; there the Pan and Orbit buttons still work.
 
 If macOS Accessibility zoom is set to use Control with scroll (it is off by default), macOS takes that gesture before HackCAD sees it; the Navigation page in Settings says so, and the Pan button, or Option + left drag in its panning form, still pans.
+
+**One row of icons (SRC-35).** The first build had buttons with words in three rows under the cube: "Show axes", "Pan" and "Orbit", "Perspective". The developer found them overly large and distracting, over the very thing a member looks at. Now four small pictures stand in one row directly under the widget, quiet until they are pointed at, and the words moved into the tooltips. A tooltip says what the button does and names the faster way, so it also teaches the gestures. 24 px is the smallest hit target the accessibility rules allow. The display mode button, which is not built yet, is to join the row as a fifth picture instead of a wide button with the mode's name; that is assumed, not asked.
```
