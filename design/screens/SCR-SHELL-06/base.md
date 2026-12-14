---
id: SCR-SHELL-06
title: View controls
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
serves: [F-VIEW-1 (E1 E2 E4 E5 S1 I2 I3 I4 I5), F-VIEW-2 (E3 I6), F-VIEW-6 (E6)]
satisfies: [F-VIEW-1.AC1, F-VIEW-1.AC2, F-VIEW-1.AC3, F-VIEW-2.AC2, F-VIEW-6.AC3]
over: SCR-SHELL-02
source: [SRC-16#p5, SRC-16#p34, SRC-16#p35, SRC-15#p18, SRC-15#p25, SRC-15#p30, SRC-20#p13, SRC-26#p16]
hash: 4eca0d0cc0fc
pins: [definition@0.2.0]
---

E1: View cube with faces "Front", "Back", "Left", "Right", "Top", "Bottom" and clickable corners | the camera | turns with the model; a click on a face or corner turns the view to it
E2: Projection button "Perspective" / "Orthographic" | the camera | below the cube
E3: Display mode button | the view | shows the current mode's name; its menu lists "Shaded", "Shaded with edges", "Wireframe", "X-ray"
E4: View label "Bottom (flipped on X)" | the camera | top centre of the viewport, only in the bottom view
E5: Front/back marker | the model's front direction | "FRONT" and "BACK" at the matching edges of the part, only in the bottom view
E6: View menu items "Realistic", "Show print colours", "Show materials" | the body appearances | one look at a time; the current one is checked
S1: state bottom view: → E4 and E5 show, the top's features are faint ghosts, and slots hidden below the surface are dashed
S2: state empty project: → only the origin planes show; "Zoom to fit" frames them
S3: state reduced motion: the system asks for less motion → the view cuts to the new direction instead of turning
I1: entry: always visible in the viewport
I2: middle-drag orbits, Shift+middle-drag pans, the wheel zooms at the pointer; "Navigation" in DLG-SHELL-03 offers Fusion-style instead
I3: 1 front, 2 top, 3 right, 4 isometric, 5 back, 6 bottom, 7 left
I4: O switches perspective and orthographic; in a sketch O is the Offset tool
I5: hovering highlights in light blue with a thin outline; a click selects with a blue, thicker outline; Shift adds; double-click takes the tangent chain or the whole body; dragging left to right selects what is inside the box, and right to left also what it crosses
I6: choosing a display mode or look keeps the camera and the selection
A1: arrow keys step through the faces and edges of the hovered body, and each is announced, such as "Top face of Extrude 1"
A2: the direction is announced after a standard view, such as "Top view"
<!-- file: prose.md -->
Everything that changes how the model is seen, without changing the model. The bottom view gets special care, because members otherwise mirror a recess by mistake.

The sources give 1 to 7 for "front, top, right, iso…" and leave the rest open; the order 5 back, 6 bottom, 7 left is assumed. Mouse navigation is an open UX question (SRC-16#p35). SketchUp-style is assumed as the default, with Fusion-style as a setting.
