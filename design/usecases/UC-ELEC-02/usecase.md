---
id: UC-ELEC-02
title: Link a KiCad board or draw a simple one
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-15#p9, SRC-16#p22, SRC-19#p4, SRC-19#p5, SRC-19#p6, SRC-19#p7, SRC-19#p8, SRC-19#p10, SRC-19#p11, SRC-19#p25]
persona: all
serves: [F-ELEC-1, F-ELEC-2]
realizes: [F-ELEC-1.UC-1, F-ELEC-2.UC-1, F-ELEC-2.UC-2, F-ELEC-2.UC-4]
satisfies: [F-ELEC-1.AC1, F-ELEC-1.AC2, F-ELEC-2.AC1, F-ELEC-2.AC2, F-ELEC-2.AC4, F-ELEC-2.AC5, F-ELEC-2.AC6, F-ELEC-2.AC9]
screens: [DLG-ELEC-01, SCR-ELEC-02, SCR-ELEC-04]
flow: FL-ELEC-01
maturity: draft
hash: 03279cb2c600
pins: [definition@0.12.4, design@0.17.4]
---

G1: Have a board in the project, ready for a case and, if it is drawn here, for the mill.
P1: The project has the Electronics tools.
T1: The member clicks Board in the Electronics toolbar.
S1: The member chooses Draw a board here in DLG-ELEC-01 and clicks Continue.
S2: In SCR-ELEC-02 the member drags a rectangle and types 220, 88 and 22 for width, height and corner radius, and checks Layers.
S3: The member drags parts from the library, types exact centres where needed, and puts the controller on the bottom with F.
S4: The member selects a net and clicks Assist, or draws the trace by hand, until no airwires are left.
S5: The member clicks Design check; it reports 0 errors and 0 unrouted.
S6: The member clicks Board to 3D and checks the heights.
S7: The member clicks Mill this board; the CAM tab opens with the job.
X1: S1 — the board is made by a fab house → the member chooses Link a KiCad file and picks the file; the board appears with the violet chip Linked · KiCad, and steps S2 to S5 and S7 are skipped.
X2: S1 — the file's KiCad version is not supported → the dialog explains it and suggests a STEP export.
X3: S3 — the board has more than 50 connections → SCR-ELEC-02 suggests KiCad; the member can carry on.
X4: S4 — Assist finds no path → nothing changes; the nets in the way are named and Make jumper is offered.
X5: S7 — the design check has errors → the board stays open with the errors listed.
X6: S7 — the bit cannot cut a gap → the gap is marked on the board, and a finer bit is offered.
O1: The project has a board that enclosures and assemblies can use. A drawn board also has a milling job tied to it.
