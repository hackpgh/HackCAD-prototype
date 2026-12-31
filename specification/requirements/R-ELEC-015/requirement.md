---
id: R-ELEC-015
title: First schematic from the netlist
status: active
version: pending
rev: 1
page: REQ.ELEC
slot: reqs
order: 15
source: [F-ELEC-3.C11, F-ELEC-3.AC12, SRC-21#p8, SRC-28#p15]
requires: [R-ELEC-001, R-ELEC-014]
constrained_by: [A-ELEC-1, A-LIB-1, A-UI-1]
design: [SCR-ELEC-03.E2, SCR-ELEC-03.E3, SCR-ELEC-03.E6, SCR-ELEC-03.S1, SCR-ELEC-03.S2, SCR-ELEC-03.I1, SCR-ELEC-03.I4]
hash: 17ec1034adcf
pins: [specification@0.21.4]
refs: [A-ELEC-1, A-LIB-1, A-UI-1]
---

C1: A-ELEC-1 MUST produce a schematic from the netlist with one symbol per part and every net drawn as lines or as net labels, without storing any connection in the schematic.
C2: A-LIB-1 MUST give every electronic library part an ANSI symbol with its pins, and A-ELEC-1 uses a box with pin names for a part without one.
C3: A-ELEC-1 MUST place symbols without overlap and draw lines that do not pass through symbols.
C4: A-ELEC-1 MUST draw a dot where three or more ends of one net meet, and none where lines only cross.
C5: A-ELEC-1 MUST label each symbol with its designator and value.
C6: A-ELEC-1 MUST keep the positions of existing symbols when a part is added, and find room for the new one.
C7: A-UI-1 MUST offer no command in the Schematic view that adds, removes or changes a connection, and say that the view is read-only when one is tried.
C8: A-ELEC-1 MUST draw every pin that belongs to a net exactly once, and join it in the drawing to the pins of its own net and to no other.
C9: A-ELEC-1 MUST NOT let two nets share a stretch of line, a bend, an end or a dot; they may only cross straight over each other.
C10: A-ELEC-1 MUST place the names of parts, pins and nets so that they overlap neither each other nor a symbol or a line.
C11: A-ELEC-1 MUST draw the same circuit the same way on every platform.
C12: A-ELEC-1 MUST NOT draw a circuit of more than 100,000 pins, and says so instead.
C13: A-UI-1 MUST read the schematic without blocking the window.
V1: The night light's schematic has 6 symbols and 6 nets, and reading its drawn lines and labels back gives the netlist.
