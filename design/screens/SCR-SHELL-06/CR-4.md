---
id: SCR-SHELL-06.CR-4
target: SCR-SHELL-06
kind: revision
version: 0.5.0
date: 2026-12-14
summary: "SRC-34 (developer prompt 2026-12-14): axis widget for free rotation in place of the cube, by the member's choice (E7, E8, S4, S5, I10-I12); Pan and Orbit buttons (E9, E10, S6, I13); scroll zooms, Option orbits, Control pans (I8, I2); Option + left drag as the middle button (I9); mockup"
pins: [definition@0.4.0]
from: b65fe6b898f1
to: 2721393763f2
---

## Clauses

@ meta.serves
- [F-VIEW-1 (E1 E2 E4 E5 S1 I2 I3 I4 I5), F-VIEW-2 (E3 I6), F-VIEW-6 (E6)]
+ [F-VIEW-1 (E1 E2 E4 E5 E7 E8 E9 E10 S1 S4 S5 S6 I2 I3 I4 I5 I8 I9 I10 I11 I12 I13 A3), F-VIEW-2 (E3 I6), F-VIEW-6 (E6)]
@ meta.satisfies
- [F-VIEW-1.AC1, F-VIEW-1.AC2, F-VIEW-1.AC3, F-VIEW-2.AC2, F-VIEW-6.AC3]
+ [F-VIEW-1.AC1, F-VIEW-1.AC2, F-VIEW-1.AC3, F-VIEW-1.AC5, F-VIEW-1.AC6, F-VIEW-1.AC7, F-VIEW-1.AC8, F-VIEW-2.AC2, F-VIEW-6.AC3]
@ meta.source
- [SRC-16#p5, SRC-16#p34, SRC-16#p35, SRC-15#p18, SRC-15#p25, SRC-15#p30, SRC-20#p13, SRC-26#p16]
+ [SRC-16#p5, SRC-16#p34, SRC-16#p35, SRC-15#p18, SRC-15#p25, SRC-15#p30, SRC-20#p13, SRC-26#p16, SRC-34]
@ E1 edit
~ View cube with faces "Front", "Back", "Left", "Right", "Top", "Bottom" and clickable corners | the camera | {+upper right of the viewport; +}turns with the model; a click on a face or corner turns the view to [-it-]{+it; shown when the member chose the cube, which is the first choice+}
@ E2 edit
~ Projection button "Perspective" / "Orthographic" | the camera | below [-the-]{+E9+} [-cube-]{+and E10+}
@ E7 insert after E5
+ Axis widget: a ring about 80 px across with balls on the axes, X red, Y green and Z blue, larger and lettered on the positive ends, smaller and paler on the negative ends | the camera, including any tilt | in place of E1 when the member chose it; turns with the model, the balls nearer the member drawn over the others
@ E8 insert after E7
+ Corner widget switch, a small button under E1 or E7 showing the other one's picture, "Show axes" or "Show view cube" | the member's setting | one of E1 and E7 shows at a time; the choice follows the member to every project
@ E9 insert after E8
+ "Pan" button with a hand | the navigation mode | under E8, beside E10; checked while on
@ E10 insert after E9
+ "Orbit" button with turning arrows | the navigation mode | beside E9; checked while on
@ S4 insert after S3
+ state axes chosen: → E7 shows in place of E1, and E8 shows the cube's picture
@ S5 insert after S4
+ state tilted: a drag on E7 left the model's up direction off the vertical of the screen, or turned the model over → E7 shows the tilt; a standard view, a ball or cube click, or the next orbit of any other kind (I2, I8, I9, E10) first turns the model upright again
@ S6 insert after S5
+ state Pan or Orbit on: E9 or E10 is checked → the pointer over the viewport is an open hand or turning arrows; a left drag pans or orbits; a left click selects nothing; the hint bar says "Drag to pan · Esc to stop" or "Drag to orbit · Esc to stop"
@ I2 edit
~ middle-drag orbits, Shift+middle-drag [-pans, the wheel zooms at the pointer;-]{+pans;+} "Navigation" in DLG-SHELL-03 offers [-Fusion-style-]{+Fusion+} [-instead-]{+style instead, where middle-drag pans and Shift+middle-drag orbits+}
@ I8 insert after I7
+ scrolling, the same in both styles: a plain wheel or a two-finger drag zooms at the pointer; with Option (Alt on Windows and Linux) held it orbits, keeping the model upright; with Control held it pans; a pinch zooms at the pointer
@ I9 insert after I8
+ Option (Alt) + left-drag acts as the middle button: it orbits in SketchUp style and pans in Fusion style, and with Shift as well it does the other; Option + left click without a drag selects as a plain click does
@ I10 insert after I9
+ dragging the ring of E7, or anywhere inside it but a ball, turns the model freely like a ball in the hand, about the point in the middle of the view: any direction, the horizon may tilt and the model may turn over (S5)
@ I11 insert after I10
+ clicking a ball of E7 turns to the view from that side, upright, as the cube faces do: X right, −X left, −Y front, Y back, Z top, −Z bottom
@ I12 insert after I11
+ clicking E8 swaps E1 and E7; the choice is saved for the member at once
@ I13 insert after I12
+ clicking E9 or E10 turns its mode on and the other off (S6); clicking it again, Esc, or starting a tool ends it
@ A3 insert after A2
+ each ball of E7 is a button announced with its view, such as "X: Right view"; E8, E9 and E10 come after E1 or E7 in the tab order and are announced with their names and whether E9 or E10 is on

## Files

```diff
--- /dev/null
+++ b/axes.svg
@@ -0,0 +1,9 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 84 84" width="84" height="84" font-family="Helvetica,Arial,sans-serif" font-size="11" font-weight="700">
+<circle cx="42" cy="42" r="38" fill="#e3e6ea" fill-opacity=".55" stroke="#7b828a" stroke-width="1.5"/>
+<g stroke-width="2.4"><path d="M42 42L18 52" stroke="#e03131" opacity=".45"/><path d="M42 42L60 56" stroke="#2f9e44" opacity=".45"/><path d="M42 42L42 66" stroke="#1971c2" opacity=".45"/>
+<path d="M42 42L66 32" stroke="#e03131"/><path d="M42 42L24 28" stroke="#2f9e44"/><path d="M42 42L42 14" stroke="#1971c2"/></g>
+<circle cx="18" cy="52" r="5" fill="#f4a3a3" stroke="#e03131"/><circle cx="60" cy="56" r="5" fill="#a8dbb4" stroke="#2f9e44"/><circle cx="42" cy="66" r="5" fill="#a5c8ec" stroke="#1971c2"/>
+<circle cx="66" cy="32" r="8" fill="#e03131"/><text x="66" y="36" text-anchor="middle" fill="#fff">X</text>
+<circle cx="24" cy="28" r="8" fill="#2f9e44"/><text x="24" y="32" text-anchor="middle" fill="#fff">Y</text>
+<circle cx="42" cy="14" r="8" fill="#1971c2"/><text x="42" y="18" text-anchor="middle" fill="#fff">Z</text>
+</svg>
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -26,2 +26,10 @@
       Image("SCR-SHELL-06/viewport.svg").resizable().frame(width: 904, height: 682).id("E5").ref("F-VIEW-1.AC2")
+      At(x: 20, y: 520) {
+        VStack(alignment: .leading, spacing: 6) {
+          Text("Axes chosen (S4): drag the ring to turn freely").font(.caption)
+          HStack(spacing: 8) { Image("SCR-SHELL-06/axes.svg").resizable().frame(width: 84, height: 84).id("E7").ref("F-VIEW-1.AC5"); Callout(7) }
+          PushButton("Show view cube")
+        }
+        .padding(8).background(.surface).border(.separator).cornerRadius(4)
+      }
       At(x: 356, y: 14) {
@@ -32,2 +40,4 @@
           HStack(spacing: 8) { Callout(1); Image("SCR-SHELL-06/cube.svg").resizable().frame(width: 78, height: 73).id("E1").ref("F-VIEW-1.AC1") }
+          HStack(spacing: 8) { Callout(8); PushButton("Show axes").id("E8").ref("F-VIEW-1.AC8") }
+          HStack(spacing: 4) { Callout(9); ToolButton("✋ Pan").id("E9").ref("F-VIEW-1.AC7"); ToolButton("⟳ Orbit").id("E10"); Callout(10) }
           HStack(spacing: 8) { Callout(2); PushButton("Orthographic").id("E2") }
--- a/prose.md
+++ b/prose.md
@@ -3 +3,9 @@
 The sources give 1 to 7 for "front, top, right, iso…" and leave the rest open; the order 5 back, 6 bottom, 7 left is assumed. So is Shift+Z for "Zoom to fit": no source names a key for it. Mouse navigation is an open UX question (SRC-16#p35). SketchUp-style is assumed as the default, with Fusion-style as a setting.
+
+**Free rotation, scrolling and navigation without a middle button (SRC-34).** The view cube and the axis widget are two pictures of the same camera, and one shows at a time (the developer's choice): the cube for members who think in named views, the axes for members who think in X, Y and Z, as in Blender. Only a drag on the axis widget rotates freely, with the horizon tilting and the model turning over, because a complex part sometimes has to be looked at that way; every other orbit keeps the model upright, as before, and the first one after a free rotation turns it upright again, so nobody is left lost upside down.
+
+Scrolling zooms, as in nearly every other application; Option (Alt) turns scrolling into orbiting and Control into panning, on a wheel and on a trackpad alike. On 14 December 2026 we looked at Fusion: on a Mac trackpad it pans with a two-finger drag, orbits with Shift and two fingers, and zooms with Control and two fingers or a pinch; with a mouse it pans with the middle button, orbits with Shift and the middle button, and zooms with the wheel. Its users ask on the Autodesk forum for one default plus modifier keys, because every trackpad gesture is a two-finger one, which is what this design does with zoom as the default. Shift is left out of the scroll mapping because macOS turns Shift + wheel into a sideways scroll and because Shift already means "add to the selection".
+
+macOS has no middle click on a trackpad, and many mice have none either. Two ways replace it. The Pan and Orbit buttons are visible and need no knowledge: while one is on, a left drag pans or orbits, so selection and box selection never clash with them, and Esc ends it. Option + left drag is the fast way, as Blender's "Emulate 3 Button Mouse" does with Alt: it behaves exactly like the middle button, so both navigation styles carry over. Control + click was not used because macOS treats it as a right click, and Shift + drag already adds to a box selection. On some Linux desktops the window manager takes Alt + drag to move windows; there the Pan and Orbit buttons still work.
+
+If macOS Accessibility zoom is set to use Control with scroll (it is off by default), macOS takes that gesture before HackCAD sees it; the Navigation page in Settings says so, and the Pan button, or Option + left drag in its panning form, still pans.
```
