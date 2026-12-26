---
id: F-VIEW-1
title: 3D viewport, view cube, standard views
status: active
version: 0.11.2
rev: 9
page: FEAT.VIEW
slot: features
order: 1
source: [SRC-42, SRC-41, SRC-38, SRC-15#p18, SRC-15#p25, SRC-16#p5, SRC-16#p6, SRC-16#p34, SRC-20#p13, SRC-34, SRC-35, SRC-36]
requires: [F-APP-1]
hash: 2f8a135fe99e
refs: [UC-1, UC-2, UC-3, UC-4]
pins: [definition@0.12.1]
---

G1: A member can look at the part from any side, point at what they mean, and never lose track of which way is up.
C1: The model is shown in 3D and can be orbited, panned and zoomed at 60 frames per second on the hardware floor (VW-1). Must.
C2: The view can be perspective or orthographic, and can jump to standard views (VW-1). Must.
C3: What is under the pointer is highlighted, and a click selects it; more can be added to the selection. Must.
C4: Looking from below is labelled as flipped, shows which edge is the front, and shows the top's features faintly (UF-25). Must.
C5: A member can turn the model freely to any orientation, tilted or upside down, to inspect a complex part, and get back to an upright standard view in one action. Must.
C6: Scrolling up and down zooms by default, as in most applications, and scrolling sideways pans; orbiting and panning are also reached with a modifier key, on a mouse wheel and on a trackpad (SRC-41). Must.
C11: Dragging on the view with the left button turns it, and the same drag with a modifier key moves it sideways, as members expect from other 3D tools (SRC-41). Must.
C7: Orbiting and panning work without a middle mouse button, on a trackpad or a two-button mouse. Must.
C9: The controls of the view take up as little of it as possible, and a member can find out what each does without trying it. Must.
C10: A grid on the ground plane gives a sense of the size of things at a glance, in the project's units, and can be turned off (SRC-38). Must.
C12: When the member moves to another step of a part's history, the view brings what that step drew or changed to its middle with a short, smooth move, keeping the direction it looks from and never coming closer by itself, so that stepping through a part never leaves the part at the edge of the view (SRC-42). Must.
C13: The member can bring the chosen step, or what is selected, to the middle of the view at any time, and can turn the automatic move of C12 off (SRC-42). Should.
AC1: The view turns to exactly front, top, right, back, bottom, left or isometric in one action (UC-1).
AC2: Pointing at a face, edge or body highlights it before the click, and the click selects the thing that was highlighted (UC-1).
AC3: Choosing the bottom view shows "Bottom (flipped on X)", a front/back marker and faint top features (SRC-20#p13, step 11) (UC-2).
AC4: Orbiting a model of 500,000 triangles stays at 60 frames per second on the hardware floor (UC-1).
AC5: A part can be turned so that its top faces down and its horizon tilts, and one action brings back an upright standard view (SRC-34) (UC-3).
AC6: With no key held, scrolling up or down on a mouse wheel or a trackpad zooms at the pointer, and a two-finger drag sideways on a trackpad pans; with Option (Alt on Windows and Linux) scrolling orbits; with Control it pans (SRC-34, SRC-41) (UC-1).
AC7: On a Mac trackpad, and with a mouse that has no middle button, a member can orbit and pan the view without any middle click (SRC-34) (UC-1).
AC16: A left drag that moves more than the system's drag distance (10 px by default) turns the view wherever it starts, over empty space, over the model or in an open sketch (except on a corner widget, an icon row, a tool's handle or a shape the drag moves), an Option (Alt) + left drag moves it sideways, and a Shift + left drag draws a selection box; a click without a drag selects as before (SRC-41) (UC-1).
AC8: The member's choice between the view cube and the free-rotation widget is the same in every project they open (SRC-34) (UC-3).
AC13: In a window of 1280 × 800 at 100 % scale, the buttons for the view, not counting the cube or the axis widget, cover no more than 10 % of the width of the 3D view and 5 % of its height (SRC-35) (UC-1).
AC14: Each view control tells in plain words what it does and its shortcut, when the pointer rests on it and when the keyboard reaches it, before it is used (SRC-35, SRC-36) (UC-1).
AC15: A new Woodworking project shows a grid on the ground (XY) plane and says how far apart its lines are, in inches; zoomed out, the lines grow further apart so they never crowd; the member can turn the grid off, and it is still off in the next project they open (UC-1). (SRC-38)
AC17: With the view turned and zoomed by the member, choosing step 3 and then step 4 of a part in its history ends each time with the middle of what the step drew or changed within 2 px of the middle of the 3D view, looked at from the same direction and from no closer than before, the move over within 300 ms, or at once when the system asks for less motion (SRC-42) (UC-4).
AC18: Choosing a step whose shape is already near the middle of the view (its middle within 15 % of the view's width and height of the view's middle) and inside the view with a margin of 7.5 % of its smaller side leaves the view where it is; a step whose shape does not fit within that margin makes the view move back just far enough for it to fit (SRC-42) (UC-4).
AC19: One key brings the chosen step into view in the same way at any time, even when it is already near the middle; with the automatic move turned off, choosing a step leaves the view where it is, and that choice holds in every project the member opens (SRC-42) (UC-4).
