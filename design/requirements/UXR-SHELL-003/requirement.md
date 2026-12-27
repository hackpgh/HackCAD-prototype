---
id: UXR-SHELL-003
title: Keyboard map
status: active
version: 0.17.3
rev: 2
maturity: draft
area: SHELL
serves: [F-APP-5, F-TYPE-3, F-VIEW-7 (C2)]
satisfies: [F-APP-5.AC4]
source: [SRC-16#p34, SRC-16#p35, SRC-15#p35, SRC-18#p18, SRC-18#p19, SRC-18#p28, SRC-32]
hash: 49b667cd5f79
pins: [definition@0.12.3]
---

C1: Single-letter keys MUST work whenever the viewport has the focus and MUST NOT act while a value field is being typed in.
C2: Outside a sketch the keys MUST be: S sketch, E extrude or push-pull, R revolve, F fillet, C chamfer, H hole, P pattern, I insert part, M joint, D dimension, V split view, B status block, G guided mode, O projection, Shift+M measure, 1 to 7 standard views, W wire and J make jumper (Electronics).
C3: Space MUST repeat the last tool, except that in a sketch with a selection it lists the valid constraints, in Test fit it plays or pauses the build order, and in the exploded view of an assembly it plays or reverses the explosion.
C4: The app-wide keys MUST be: Enter commit, Esc cancel then clear, Tab next value field, Ctrl/Cmd+Z undo, Shift+Ctrl/Cmd+Z redo, Ctrl/Cmd+S save, Ctrl/Cmd+K command search, Ctrl/Cmd+E export, Ctrl/Cmd+1 to 5 workspaces, F1 help.
C5: In a sketch, the sketch tools' own letters MUST take precedence over C2.
C6: Every shortcut MUST show beside its command in menus, hover cards and command search.
V1: A script presses each key in the model, in a sketch and in a value field and checks the command that runs.
