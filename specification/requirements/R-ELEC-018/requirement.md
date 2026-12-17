---
id: R-ELEC-018
title: Jumpers
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 18
source: [F-ELEC-2.C6, F-ELEC-2.AC7, F-ELEC-2.AC8, SRC-15#p32, SRC-21#p12, SRC-28#p14]
requires: [R-ELEC-011, R-ELEC-012, R-ELEC-016]
constrained_by: [A-ELEC-1, A-ELEC-2, A-EVAL-1, A-LIB-1, A-UI-1]
design: [SCR-ELEC-02.E14, SCR-ELEC-02.E15, SCR-ELEC-02.I8]
hash: 1daf0571d525
pins: [specification@0.10.15]
---

C1: A-LIB-1 MUST provide a jumper pad part with a 0.9 mm drill and a 2.0 mm copper ring, both changeable per machine, that can be placed by hand like any part.
C2: A-ELEC-2 MUST turn a selected airwire, trace or overlap into a jumper: two jumper pads joined by a straight wire on the parts side, with the rest of the connection routed in copper at the board's rules.
C3: A-ELEC-2 MUST choose the pads' distance as the smallest multiple of 0.1 in (2.54 mm) for which both pads and the remaining copper meet the rules.
C4: A-ELEC-2 MUST leave the board unchanged and say why when no such jumper up to 2.0 in is found.
C5: A-ELEC-1 MUST number jumpers J1, J2 and so on, list them as parts with their length, and count the connection as made.
C6: A-ELEC-1 MUST let a jumper be swapped for a 0 Ω resistor part when its length lies within that part's lead span.
C7: A-ELEC-1 MUST include a jumper's holes in the drill list, its pads in the copper, and its wire with its length in the BOM and build sheet.
C8: A-ELEC-1 MUST NOT show the jumper in the breadboard and schematic views as anything but the ordinary connection it makes.
C9: A-ELEC-2 MUST turn a jumper back into a trace by removing its pads and routing in copper, or keep the jumper and name the nets in the way when there is no path.
C10: A-UI-1 MUST run Make jumper with J on the selection and draw the jumper as a dashed arc.
C11: A-EVAL-1 MUST build a jumper in the 3D board as a wire body 1 mm above the parts side.
V1: Making the night light's 5V airwire a jumper adds J1 with pads 0.3 in apart, gives 10 of 10 connections and passes the design check.
