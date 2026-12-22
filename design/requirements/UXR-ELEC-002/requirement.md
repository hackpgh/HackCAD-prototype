---
id: UXR-ELEC-002
title: Colours and marks on boards
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-16#p9, SRC-21#p2, SRC-28#p10, SRC-28#p14, SRC-28#p20]
serves: [F-ELEC-2, F-ELEC-3, F-ELEC-4]
applies_to: [SCR-ELEC-01, SCR-ELEC-02, SCR-ELEC-05]
maturity: draft
hash: 211437d6fe2e
pins: [definition@0.11.2, design@0.16.15]
---

C1: Every state on a board MUST differ in shape as well as colour: a good hole has a tick, a bad hole a cross, an airwire is dashed, an overlap is hatched, a free part is a dashed outline with the tag "free".
C2: Blue MUST be used for airwires, free parts and the next connection, red only for what will not work, amber for warnings, and violet for references and linked boards.
C3: Wires on a supply net MUST be red, wires on ground black, and other nets take colours from a palette that contains neither.
V1: In a greyscale capture, good and bad holes, airwires, traces and overlaps can still be told apart.
