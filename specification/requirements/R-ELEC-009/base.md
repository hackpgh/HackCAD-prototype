---
id: R-ELEC-009
title: Trace rules from the milling bit
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 9
source: [F-ELEC-2.C3, F-ELEC-2.AC3, SRC-15#p32, SRC-19#p10, SRC-28#p13]
requires: [R-ELEC-008]
constrained_by: [A-ELEC-1, A-PROF-1, A-UI-1]
design: [SCR-ELEC-02.E6, SCR-ELEC-02.S2, DLG-ELEC-02.E3]
hash: 835602034bb0
pins: [specification@0.21.3]
---

C1: A-ELEC-1 MUST work out the cut width of a V-bit as tip width + 2 × depth × tan(half the bit angle), and of an end mill as its diameter.
C2: A-ELEC-1 MUST set the smallest clearance to the larger of 0.4 mm and twice the cut width, rounded up to the next 0.05 mm.
C3: A-ELEC-1 MUST set the smallest trace width by the same rule as the clearance, and the starting trace width to the larger of 0.6 mm and that smallest width.
C4: A-ELEC-1 MUST work the rules out again when the machine, bit or cutting depth changes, and report traces that no longer meet them without changing them.
C5: A-ELEC-1 MUST accept larger values typed by the member and refuse smaller ones with the error `below_bit_minimum` and the smallest value allowed.
C6: A-ELEC-1 MUST use 0.6 mm width and 0.4 mm clearance, marked as not checked against a bit, while no bit is chosen.
C7: A-UI-1 MUST show the rules with the bit and depth they come from.
V1: A 30° V-bit with a 0.1 mm tip at 0.1 mm depth gives 0.6 mm traces and 0.4 mm clearance; a 60° bit with a 0.2 mm tip at 0.15 mm gives 0.75 mm for both.
<!-- file: TC-1.md -->
---
id: TC-1
title: Rules for three bits
verifies: [C1, C2, C3]
---

GoogleTest.
Given a 30° V-bit, tip 0.1 mm, depth 0.1 mm, then the cut width is 0.1536 ± 0.0001 mm, the smallest clearance 0.40, the smallest width 0.40 and the starting width 0.60 mm.
Given a 60° V-bit, tip 0.2 mm, depth 0.15 mm, then the cut width is 0.3732 mm and all three values are 0.75 mm.
Given a 1/16 in (1.5875 mm) end mill, then the smallest clearance is 3.20 mm.
<!-- file: TC-2.md -->
---
id: TC-2
title: Changing and typing rules
verifies: [C4, C5, C6]
---

GoogleTest.
Given a board without a bit, then the rules are 0.6 and 0.4 mm and marked as not checked.
Given a board with 0.6 mm traces and the 30° bit, when the bit is changed to the 60° one, then the design check lists every trace as too narrow, and their width is still 0.6 mm.
When the clearance is set to 0.5 mm with the 30° bit, then it is accepted; when it is set to 0.3 mm, then the result is `below_bit_minimum` with 0.40.
<!-- file: TC-3.md -->
---
id: TC-3
title: The rules on screen
verifies: [C7]
---

Qt Test.
Given the handheld board with the 30° V-bit at 0.1 mm, then the panel reads Width 0.6 mm, Clearance 0.4 mm and "From the 30° V-bit at 0.1 mm".
When 0.3 is typed into Clearance, then the field keeps 0.4 and shows the smallest allowed value.
<!-- file: prose.md -->
**Requirement.** The board's rules come from the bit that will cut it. The width of the cut depends on the bit:

- V-bit: tip width + 2 × depth × tan(half the bit angle);
- end mill: its diameter.

The smallest clearance between traces is twice that width, but never under 0.4 mm, rounded up to the next 0.05 mm. The smallest trace width follows the same rule. New traces start at 0.6 mm, or at the smallest width when that is larger.

A 30° V-bit with a 0.1 mm tip, 0.1 mm deep, cuts 0.154 mm wide. The rules are then 0.6 mm traces with 0.4 mm clearance. A 60° bit with a 0.2 mm tip, 0.15 mm deep, cuts 0.373 mm wide, which gives 0.75 mm for both.

Changing the machine, bit or depth changes the rules. Existing traces are not altered, but those that no longer fit are listed. A member can ask for more room, never for less. Without a bit the board uses 0.6 and 0.4 mm and says they are not checked. The panel shows where the numbers come from: "From the 30° V-bit at 0.1 mm".

**Rationale.** SRC-28#p13 gives 0.4 mm as the common minimum for hobby milling, 0.5 to 0.6 mm as safer, and "at least twice the bit width" for clearance. The handheld tutorial uses 0.6 and 0.4 mm with a 30° V-bit. The tip widths, depths and rounding are assumed.

**Verification.** Core tests compute both example bits and an end mill, and try values that are too small. A shell test changes the bit and reads the panel.
