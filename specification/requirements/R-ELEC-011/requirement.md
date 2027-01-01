---
id: R-ELEC-011
title: Board to 3D
status: active
version: pending
rev: 2
page: REQ.ELEC
slot: reqs
order: 11
source: [F-ELEC-2.C7, F-ELEC-2.AC6, SRC-15#p8, SRC-19#p11]
requires: [R-ELEC-008]
constrained_by: [A-ELEC-1, A-EVAL-1, A-KERN-1, A-UI-1]
design: [SCR-ELEC-02.E16, SCR-ELEC-02.S8]
hash: cd6a2fd36886
pins: [specification@0.21.3]
refs: [A-ELEC-1, A-EVAL-1, A-UI-1]
---

C1: A-ELEC-1 MUST describe any board (drawn, linked, proto or reference) in one common form: outline, thickness, holes, and per component its body, position, side, height, ports and whether it runs warm.
C2: A-EVAL-1 MUST build from that form one solid for the board with its mounting and drill holes cut, and one body per component.
C3: A-EVAL-1 MUST use the library part's own 3D body, or a box of its outline and height when it has none.
C4: A-EVAL-1 MUST give a component without a known height a flat 1 mm box and report it as having no height.
C5: A-EVAL-1 MUST rebuild the board's solid after the board is edited, keeping the names of its holes, faces and ports so that joints, sketches and openings on them survive.
C6: A-UI-1 MUST list the parts without a height after Board to 3D and accept a typed height for each.
V1: The night light board becomes one board solid and 6 component bodies.
