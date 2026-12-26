---
id: F-DRW-3
title: Hole tables and thread callouts
status: active
version: 0.2.0
rev: 0
page: FEAT.DRW
slot: features
order: 3
source: [SRC-15#p8, SRC-15#p20, SRC-16#p24, SRC-22#p19]
requires: [F-DRW-1, F-FEAT-5]
hash: 841c7ab89d78
pins: [definition@0.11.2]
---

G1: A plate with twenty holes is unreadable with twenty dimensions, and a hand-written hole list is easily wrong.
C1: Must: a sheet can list all holes of a view with their position, size and depth (MC-3).
C2: Must: holes are tagged so a reader finds each row on the part.
C3: Must: holes and threads are called out in the usual shop notation, taken from the hole itself (MC-3).
AC1: A plate with four tapped M5 holes and two counterbored holes gets a table with six rows, and each row's tag is beside its hole (UC-1) (SRC-16#p24, UC-15 frame 4).
AC2: Moving a hole or changing its thread in the model changes its row and its callout (UC-1).
AC3: The callout of a tapped hole names its thread and depth without the member typing them (UC-1) (SRC-22#p8, step 6; SRC-22#p19, step 17).
<!-- file: prose.md -->
**Problem.** The person at the drill press needs a list: which hole, where, how big, how deep. Written by hand, that list is the part of a drawing most often wrong.

**Change.** HackCAD knows every hole it made. One action places a table with each hole's tag, position, size and depth, and puts the tags beside the holes. Single callouts read like any shop drawing, for example "4X M5×0.8 ↧10" for four tapped holes 10 mm deep, and both follow the model.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Give the shop a hole list
---

**Actor:** a member drawing a drilled plate. **Precondition:** the plate's holes were made with the hole tool.

**Goal:** drilling information that is complete and readable.

**Outcome:** a table and tags that match the model's holes, and stay matched.
