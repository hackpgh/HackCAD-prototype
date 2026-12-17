---
id: R-VIEW-015
title: Icon buttons under the corner widget
status: active
version: 0.10.1
rev: 3
page: REQ.VIEW
slot: reqs
order: 15
source: [F-VIEW-1.C2, F-VIEW-1.C9, F-VIEW-1.AC7, F-VIEW-1.AC8, F-VIEW-1.AC13, F-VIEW-1.AC14, SRC-35, SRC-36]
constrained_by: [A-UI-1]
design: [SCR-SHELL-06.E2, SCR-SHELL-06.E8, SCR-SHELL-06.E9, SCR-SHELL-06.E10, SCR-SHELL-06.E11, SCR-SHELL-06.I14, SCR-SHELL-06.A3, SCR-SHELL-06.A4]
requires: [R-VIEW-002, R-VIEW-013, R-VIEW-014]
hash: 7cc49bc57a61
refs: [A-UI-1, SCR-SHELL-06]
pins: [specification@0.10.15]
---

C1: A-UI-1 MUST show the corner widget's switch, "Pan", "Orbit" and the projection button, in this order, in one row as pictures without words.
C2: A-UI-1 MUST place the row at most 4 px below the view cube or the axis widget and centred on it within 1 px, and keep it inside the viewport in one row at every interface scale and at the smallest window.
C3: A-UI-1 MUST make each button 24 × 24 px at 100 %, with at most 4 px between two, growing with the interface scale.
C4: A-UI-1 MUST draw a button without frame and background until it is hovered, focused or on, and a button that is on with both a frame and a background.
C5: A-UI-1 MUST picture on the switch the widget that a click brings, and on the projection button a floor grid, with lines that run together in the distance while the perspective view is on and a flat, even grid while the orthographic view is on.
C6: A-UI-1 MUST show a tooltip when the pointer rests on a button and when the keyboard reaches it, saying what a click does and its key or gesture in the words of SCR-SHELL-06, with Option on macOS and Alt on Windows and Linux.
C7: A-UI-1 MUST leave out of a tooltip a key that does something else at the moment, such as O while a sketch is open.
C8: A-UI-1 MUST give the buttons the accessible names "Show axes" or "Show view cube", "Pan", "Orbit", and "Perspective" or "Orthographic", and put them in the tab order after the corner widget in the order of the row.
C9: A-UI-1 MUST keep the pictures at a contrast of at least 3:1 to the viewport behind them, the model included, in the light, dark and high contrast themes.
C10: A-UI-1 MUST place a tooltip where it covers no button of the row, below the row or above it at the bottom of the screen, and take it away when its button is hidden, is clicked or comes to say something else.
C11: A-UI-1 MUST keep the row, without the view cube or the axis widget, within 10 % of the width and 5 % of the height of the 3D view in a window of 1280 × 800 at 100 % scale.
V1: A word stands on one of the buttons, or a member cannot find out what one does without clicking it.
