---
id: SCR-SHELL-06
title: View controls
status: active
version: 0.17.4
rev: 16
maturity: draft
area: SHELL
serves: [F-VIEW-1 (E1 E2 E4 E5 E7 E8 E9 E10 E11 E12 E13 S1 S2 S4 S5 S6 S7 I2 I3 I4 I5 I8 I9 I10 I11 I12 I13 I14 I15 I16 I7 I17 I18 E14 S8 A3 A4), F-VIEW-2 (E3 I6), F-VIEW-6 (E6)]
satisfies: [F-VIEW-1.AC1, F-VIEW-1.AC2, F-VIEW-1.AC3, F-VIEW-1.AC5, F-VIEW-1.AC6, F-VIEW-1.AC7, F-VIEW-1.AC8, F-VIEW-1.AC13, F-VIEW-1.AC14, F-VIEW-1.AC15, F-VIEW-1.AC16, F-VIEW-1.AC17, F-VIEW-1.AC18, F-VIEW-1.AC19, F-VIEW-2.AC2, F-VIEW-6.AC3]
over: SCR-SHELL-02
source: [SRC-42, SRC-41, SRC-16#p5, SRC-16#p34, SRC-16#p35, SRC-15#p18, SRC-15#p25, SRC-15#p30, SRC-20#p13, SRC-26#p16, SRC-34, SRC-35, SRC-36, SRC-38]
hash: efc9059b27a3
pins: [definition@0.12.4]
refs: [DLG-SHELL-03, SCR-MODEL-01, SCR-MODEL-02]
---

E1: View cube with faces "Front", "Back", "Left", "Right", "Top", "Bottom" and clickable corners | the camera | upper right of the viewport; turns with the model; a click on a face or corner turns the view to it; shown when the member chose the cube, which is the first choice
E2: Projection button, a floor grid whose lines run together in the distance while the view is in perspective, or a flat, even grid while it is orthographic | the camera | fourth in E11; tooltip "Perspective: far things look smaller. Click for a flat view (O)" or "Flat view (orthographic): parallel edges stay parallel. Click for perspective (O)"
E3: Display mode button, a box drawn in the current mode | the view | fifth and last in E11; tooltip with the current mode's name and what it shows; its menu, right under the button, lists "Shaded", "Shaded with edges", "Wireframe", "X-ray", the current one checked; View ▸ Display has the same list; "Shaded with edges" at first; each workspace keeps its own choice while the project is open, and the choice is not saved with the project
E4: View label "Bottom (flipped on X)" | the camera | top centre of the viewport, beside the corner widget or at the bottom where there is no room, only in the bottom view
E5: Front/back marker | the model's front direction | "FRONT" and "BACK" at the matching edges of the part, small letters without a box, only in the bottom view
E7: Axis widget: a ring about 80 px across with balls on the axes, X red, Y green and Z blue, larger and lettered on the positive ends, smaller and paler on the negative ends | the camera, including any tilt | in place of E1 when the member chose it; turns with the model, the balls nearer the member drawn over the others
E8: Corner widget switch, showing the other widget's picture | the member's setting | first in E11; tooltip "Show axes: drag them to turn the model freely" or "Show view cube: click a side to look at it"; one of E1 and E7 shows at a time; the choice follows the member to every project
E9: Pan button, a hand | the navigation mode | second in E11; checked while on; tooltip "Pan: drag to move the view (Option + drag, Control + scroll)", with Alt and Ctrl on Windows and Linux
E10: Orbit button, turning arrows | the navigation mode | third in E11; checked while on; tooltip "Orbit: drag to turn the view, also over the model; clicks select nothing (Option + scroll)", with Alt on Windows and Linux
E11: Icon row: E8, E9, E10, E2 and E3 side by side in one row, pictures without words | - | directly under E1 or E7 and centred on it; each button 24 × 24 px at 100 % (larger with the interface scale); no frame or background until it is pointed at, focused or on
E12: Ground grid | the camera and the project's units | on the Top plane (XY) behind the bodies, 1 px lines in the grid colour, the lines through the origin in the axis red (X) and green (Y) at half strength; the step is the smallest of the project's unit steps that keeps lines at least 20 px apart where the view looks at the plane, as the sketch grid does; it fades out over the outer quarter of its extent and while the view looks within 10° of along the plane
E13: View menu item "Show grid" | the member's setting | checked at first; no button in the viewport
E6: View menu items "Realistic", "Show print colours", "Show materials" | the body appearances | one look at a time; the current one is checked
E14: View menu item "Bring into view", key Shift+F | the chosen steps, else the selection, else the whole model | right after "Zoom to fit"; no button in the viewport
S1: state bottom view: → E4 and E5 show, the outlines of the top's features are faint dotted ghosts, and slots hidden below the surface are dashed; a view turned, tilted or rolled by more than 1° has none of them
S2: state empty project: → the origin planes and E12 show; "Zoom to fit" frames the planes
S3: state reduced motion: the system asks for less motion → the view cuts to the new direction instead of turning
S4: state axes chosen: → E7 shows in place of E1, and E8 shows the cube's picture
S5: state tilted: a drag on E7 left the model's up direction off the vertical of the screen, or turned the model over → E7 shows the tilt; a standard view, a ball or cube click, or the next orbit of any other kind (I2, I8, I9, E10) first turns the model upright again
S7: state grid off: E13 unchecked → E12 is not drawn and the status bar shows no grid step; while a sketch is open E12 is not drawn either, as the sketch has its own grid
S8: state bringing into view: what the chosen step drew or changed is off the middle of the viewport, or does not fit in it with room around it → the camera glides for about 200 ms (cuts at once in S3) until the middle of that area is at the middle of the viewport, looking from the same direction, with the same tilt and projection; it moves back only as far as the area needs to fit with a margin of 7.5 % of the viewport's smaller side on every edge, and never comes closer
S6: state Pan or Orbit on: E9 or E10 is checked → the pointer over the viewport is an open hand or turning arrows; a left drag pans or orbits; a left click selects nothing; the hint bar says "Drag to pan · Esc to stop" or "Drag to orbit · Esc to stop"
I1: entry: always visible in the viewport
I2: middle-drag orbits, Shift+middle-drag pans; "Navigation" in DLG-SHELL-03 offers Fusion style instead, where middle-drag pans and Shift+middle-drag orbits
I3: 1 front, 2 top, 3 right, 4 isometric, 5 back, 6 bottom, 7 left
I4: O switches perspective and orthographic; in a sketch O is the Offset tool
I5: hovering highlights in light blue with a thin outline; a click selects with a blue, thicker outline; Shift adds; double-click takes the tangent chain or the whole body; Shift + drag draws the selection box (I16): left to right it selects what is inside the box, right to left also what it crosses, replacing the selection; the box gesture is provisional, to be decided again with testers (SRC-41)
I6: choosing a display mode or look keeps the camera and the selection; in "Wireframe" and "X-ray" a click takes what is in front, the next click at the same place what is behind it, and after the last one the first again
I7: Shift+Z, or "Zoom to fit" in the "View" menu → frames the selection, for a chosen step what it drew or changed (I17), or the whole model when nothing is selected, filling the viewport; the menu also lists the seven views, "Perspective" and "Bring into view" (E14)
I8: scrolling, the same in both styles: a plain wheel notch up or down, or a two-finger drag that begins mostly up or down, zooms at the pointer; a two-finger drag that begins mostly sideways pans, following the fingers in both directions until it and its momentum end, and a sideways wheel notch (a tilt wheel, or Shift + wheel on macOS) pans sideways; with Option (Alt on Windows and Linux) held it orbits, keeping the model upright; with Control held it pans; a pinch zooms at the pointer
I9: Option (Alt) + left-drag pans, in both styles, also with Shift held and while E9 or E10 is on, keeping the point under the pointer under it; Option + left click without a drag selects as a plain click does
I10: dragging E7 turns the model freely like a ball in the hand, about the point in the middle of the view: any direction, the horizon may tilt and the model may turn over (S5); along the ring only the horizon tilts; a drag that begins on a ball turns the model too, once the pointer has moved 4 px, so a shaking hand still clicks (I11)
I11: clicking a ball of E7 turns to the view from that side, upright, as the cube faces do: X right, −X left, −Y front, Y back, Z top, −Z bottom
I12: clicking E8 swaps E1 and E7; the choice is saved for the member at once
I13: clicking E9 or E10 turns its mode on and the other off (S6); clicking it again, Esc, or starting a tool ends it
I14: resting the pointer on a button of E11, or reaching it with Tab, shows its tooltip: what it does and its key or gesture; a key that means something else at the moment, as O in a sketch, is left out
I15: View ▸ Show grid turns E12 off and on at once; the choice is saved for the member and holds in every project they open
I16: a left drag with no key held turns the view as the orbit of I2 does, in both styles, once the pointer has moved the system's drag distance; a press that moves less is a click (I5); it starts wherever the pointer is, over the model or empty space, except on what takes the press first: the corner widget and E11, a tool's handle, and in an open sketch its shapes, which a drag moves; in a project that has at least one step, with nothing selected and no tool on, the hint bar says "Click to select · Drag to turn the view · Option + drag to move it · Shift + drag for a box", with Alt on Windows and Linux
I17: choosing a step — a click or the arrow keys in the history bar (SCR-MODEL-02.I1), Roll back to here in its menu, its row in the model tree (SCR-MODEL-01.I2), or dragging the rollback bar to just after it — brings what the step drew or changed into view (S8) once its shape shows: a sketch's curves, the faces a feature made or changed; the part's bodies when the step has none (failed, not built, suppressed); all of them for several steps chosen together, the part for a part's row, the finished part after Roll to end; nothing moves when the middle of that area is already within 15 % of the viewport's width and height of the middle and the area fits with the margin; hovering a step, or a click that only changes the Split view's left side, moves nothing; a drag, scroll or key that moves the view stops the glide where it is; "Bring a chosen step into view" in Settings (DLG-SHELL-03.E7), on at first, turns it off
I18: Shift+F, or View ▸ Bring into view (E14) → S8 for the chosen steps, else for the selection, else for the whole model, even when the area is already near the middle
A1: arrow keys step through the faces and edges of the hovered body, and each is announced, such as "Top face of Extrude 1"
A2: the direction is announced after a standard view, such as "Top view"
A3: each ball of E7 is a button announced with its view, such as "X: Right view"; E8, E9 and E10 come after E1 or E7 in the tab order and are announced with their names and whether E9 or E10 is on
A4: the buttons of E11 have names without seeing the pictures: "Show axes" or "Show view cube", "Pan", "Orbit", "Perspective" or "Orthographic", and the display mode with its name; on and off differ by a frame as well as by colour
