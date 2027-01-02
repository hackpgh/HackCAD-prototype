---
id: R-ELEC-029
title: Case outline ghost and Place from case
status: active
version: pending
rev: 2
page: REQ.ELEC
slot: reqs
order: 29
source: [F-ELEC-5.C5, F-ELEC-5.C6, F-ELEC-5.AC7, F-ELEC-5.AC8, F-ELEC-5.AC9, SRC-15#p32, SRC-19#p7, SRC-28#p19]
requires: [R-ELEC-008]
constrained_by: [A-ELEC-1, A-ASM-1, A-SOLV-1, A-REND-1, A-UI-1]
design: [SCR-ELEC-02.E12, SCR-ELEC-02.E13, SCR-ELEC-02.I9, SCR-ELEC-02.I10]
hash: 424e54a9c080
pins: [specification@0.21.4]
refs: [A-ASM-1, A-ELEC-1, A-REND-1, A-UI-1]
---

C1: A-REND-1 MUST show the outline of the project's case around the board in Board view as a violet dashed reference labelled REF, or, before a case exists, an outline 10 mm outside the board; the case is what Enclosure or Cutout made for this board and every drawn body that covers at least a third of it, seen from above.
C2: A-ELEC-1 MUST keep this outline out of the board's copper, design check, exports and snapshot.
C3: A-ASM-1 MUST position the selected part from a picked opening of the case: with the middle of its outline, or of its picture when it is a display whose picture is known, on the middle of a window, and with its own centre on the axis of a round hole, as a relation to the opening that is kept with the placement of the part.
C4: A-ELEC-1 MUST keep the part aligned with the opening when the case changes, in the same undo step, and leave it where it is when the opening is no longer found.
C5: A-ASM-1 MUST record for each relation between a part and the case which side drives, starting with the one that existed first, and reverse it on request: Case → Part positions the part, Part → Case positions the opening by moving the sketch it was cut from. An opening that Cutout made for a part follows that part always.
C6: A-ASM-1 MUST refuse a relation or a reversal that would make a part and the case depend on each other, with `drive_cycle` and both names, and change nothing; likewise a reversal when the opening has no sketch of its own, with what to do instead.
C7: A-UI-1 MUST show the direction on the constraint's chip as "Case → Part" or "Part → Case", with a click on the arrow to reverse it.
C8: A-ELEC-1 MUST offer only openings that are parallel to the board, where the case was drawn, and not where an assembly puts it.
V1: A display placed from the case's window stays centred when the window is moved by 5 mm.
