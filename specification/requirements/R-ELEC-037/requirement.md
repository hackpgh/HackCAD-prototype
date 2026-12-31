---
id: R-ELEC-037
title: Cables, cable path and cable chain
status: active
version: pending
rev: 1
page: REQ.ELEC
slot: reqs
order: 37
source: [F-ELEC-7.C3, F-ELEC-7.C4, F-ELEC-7.AC3, F-ELEC-7.AC4, SRC-15#p28, SRC-19#p8, SRC-22#p18, SRC-27#p20]
requires: [R-ELEC-031, R-ELEC-035]
constrained_by: [A-ASM-1, A-ELEC-1, A-EVAL-1, A-UI-1]
design: [SCR-ELEC-06.E6, SCR-ELEC-06.S4, SCR-ELEC-09.E4, SCR-ELEC-09.E6]
hash: fa6b251a3e7a
pins: [specification@0.21.4]
refs: [A-ASM-1, A-ELEC-1, A-EVAL-1, A-UI-1]
---

C1: A-ELEC-1 MUST keep the wires between two parts as one cable when the member says so, with a thickness and a smallest bend radius that can be unknown.
C2: A-ASM-1 MUST lay a cable between its two connectors as a smooth curve that leaves each connector straight for at least 5 mm, with points the member can move.
C3: A-ELEC-1 MUST report each cable whose bend is tighter than its smallest, with both radii, each cable whose smallest bend is not known, and each cable that passes through a body, checked at rest and at both ends of the travel of every joint that moves it.
C4: A-UI-1 MUST ask how a cable travels, as a free cable or in a cable chain, when a joint moves one of its ends.
C5: A-EVAL-1 MUST size a cable chain with a bend radius of the smallest of 18, 28 and 38 mm that is at least the smallest bend of every cable in it, and a length of half the travel plus π times that radius plus 20 mm, rounded up to whole links of 10 mm.
C6: A-ELEC-1 MUST refuse a chain when no radius is large enough, naming the cable.
C7: A-ELEC-1 MUST give a cable in a chain the chain's length plus its fixed runs in the wiring list.
V1: The slider's chain for 500 mm of travel and a cable that bends to 15 mm has a radius of 18 mm and 33 links.
