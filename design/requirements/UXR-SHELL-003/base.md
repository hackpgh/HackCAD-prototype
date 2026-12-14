---
id: UXR-SHELL-003
title: Keyboard map
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
serves: [F-APP-5, F-TYPE-3]
satisfies: [F-APP-5.AC4]
source: [SRC-16#p34, SRC-16#p35, SRC-15#p35, SRC-18#p18, SRC-18#p19]
hash: fc2a88f7d994
pins: [definition@0.2.0]
---

C1: Single-letter keys MUST work whenever the viewport has the focus and MUST NOT act while a value field is being typed in.
C2: Outside a sketch the keys MUST be: S sketch, E extrude or push-pull, R revolve, F fillet, C chamfer, H hole, P pattern, I insert part, M joint, D dimension, V split view, B status block, G guided mode, O projection, 1 to 7 standard views, W wire and J make jumper (Electronics).
C3: Space MUST repeat the last tool, except that in a sketch with a selection it lists the valid constraints, and in an exploded view it plays or reverses the explosion.
C4: The app-wide keys MUST be: Enter commit, Esc cancel then clear, Tab next value field, Ctrl/Cmd+Z undo, Shift+Ctrl/Cmd+Z redo, Ctrl/Cmd+S save, Ctrl/Cmd+K command search, Ctrl/Cmd+E export, Ctrl/Cmd+1 to 5 workspaces, F1 help.
C5: In a sketch, the sketch tools' own letters MUST take precedence over C2.
C6: Every shortcut MUST show beside its command in menus, hover cards and command search.
V1: A script presses each key in the model, in a sketch and in a value field and checks the command that runs.
<!-- file: prose.md -->
The sources give some letters two meanings: M is Joint in the UX design and Measure in the reference guide, and Space, O, R and C differ inside a sketch. This map follows the UX design outside sketches and leaves the letters inside a sketch to the sketch design. Measure has no shortcut here.
