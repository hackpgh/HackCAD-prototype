---
id: F-VIEW-1
title: 3D viewport, view cube, standard views
status: active
version: 0.4.1
rev: 2
page: FEAT.VIEW
slot: features
order: 1
source: [SRC-15#p18, SRC-15#p25, SRC-16#p5, SRC-16#p6, SRC-16#p34, SRC-20#p13, SRC-34, SRC-35, SRC-36]
requires: [F-APP-1]
hash: c081c4b3e1e6
refs: [UC-1, UC-2, UC-3]
---

G1: A member can look at the part from any side, point at what they mean, and never lose track of which way is up.
C1: The model is shown in 3D and can be orbited, panned and zoomed at 60 frames per second on the hardware floor (VW-1). Must.
C2: The view can be perspective or orthographic, and can jump to standard views (VW-1). Must.
C3: What is under the pointer is highlighted, and a click selects it; more can be added to the selection. Must.
C4: Looking from below is labelled as flipped, shows which edge is the front, and shows the top's features faintly (UF-25). Must.
C5: A member can turn the model freely to any orientation, tilted or upside down, to inspect a complex part, and get back to an upright standard view in one action. Must.
C6: Scrolling zooms by default, as in most applications; orbiting and panning are reached with a modifier key, on a mouse wheel and on a trackpad. Must.
C7: Orbiting and panning work without a middle mouse button, on a trackpad or a two-button mouse. Must.
C8: Under the view cube or the axis widget, a row of four icon buttons without words switches between the two widgets, turns Pan on, turns Orbit on, and switches between perspective and orthographic. Each has a tooltip that says what a click does and its key or gesture. Must.
AC1: The view turns to exactly front, top, right, back, bottom, left or isometric in one action (UC-1).
AC2: Pointing at a face, edge or body highlights it before the click, and the click selects the thing that was highlighted (UC-1).
AC3: Choosing the bottom view shows "Bottom (flipped on X)", a front/back marker and faint top features (SRC-20#p13, step 11) (UC-2).
AC4: Orbiting a model of 500,000 triangles stays at 60 frames per second on the hardware floor (UC-1).
AC5: A part can be turned so that its top faces down and its horizon tilts, and one action brings back an upright standard view (SRC-34) (UC-3).
AC6: With no key held, scrolling on a mouse wheel or a trackpad zooms at the pointer; with Option (Alt on Windows and Linux) it orbits; with Control it pans (SRC-34) (UC-1).
AC7: On a Mac trackpad, and with a mouse that has no middle button, a member can orbit and pan the view without any middle click (SRC-34) (UC-1).
AC8: The member's choice between the view cube and the free-rotation widget is the same in every project they open (SRC-34) (UC-3).
AC9: The four icon buttons stand in one row below the cube or the axis widget, in the order switch, Pan, Orbit, projection, each 24 by 24 px at 100 % scale, and the row stays inside the viewport at every interface scale and in the smallest window (SRC-35) (UC-1).
AC10: With Pan on, a left drag pans and selects nothing; with Orbit on, a left drag orbits and selects nothing; clicking the button again or pressing Esc ends the mode (SRC-34, SRC-35) (UC-1).
AC11: The projection icon is a floor grid whose lines run together in the distance in perspective and are a flat, even grid in orthographic, and it is still readable at 16 px (SRC-36) (UC-1).
AC12: Resting the pointer on an icon, or reaching it with the keyboard, shows a tooltip in plain words that names what a click does and its key; a key that does something else at that moment, such as O while a sketch is open, is left out (SRC-35, SRC-36) (UC-1).
