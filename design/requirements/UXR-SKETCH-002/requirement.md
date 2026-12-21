---
id: UXR-SKETCH-002
title: Keys inside sketch mode
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-2, F-SKT-3, F-SKT-8]
applies_to: [SCR-SKETCH-01, DLG-SKETCH-02, SCR-SKETCH-04]
source: [SRC-16#p34, SRC-16#p35, SRC-18#p8, SRC-18#p18, SRC-20#p7]
maturity: draft
hash: a3abe204ffc0
pins: [definition@0.10.2, design@0.15.11]
---

C1: In sketch mode a plain letter MUST start a drawing tool and Shift with a letter MUST apply a constraint.
C2: Sketch keys MUST take precedence over the workspace keys they share, such as C (Circle, not Chamfer), O (Offset, not orthographic) and R (Rectangle, not Revolve), only while a sketch is open.
C3: Letter keys MUST do nothing to the sketch while a value field is being typed in.
C4: Every tool and constraint MUST show its key in its tooltip and in the command search.
V1: With a sketch open, C starts Circle; with a value field focused, C types a letter; after Finish sketch, C starts Chamfer.
