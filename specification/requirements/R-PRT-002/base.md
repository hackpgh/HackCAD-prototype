---
id: R-PRT-002
title: Printer clearances by name
status: active
version: 0.2.0
rev: 0
page: REQ.PRT
slot: reqs
order: 2
source: [F-PRT-1.C3, F-PRT-1.C4, F-PRT-1.AC4, F-PRT-1.AC5]
constrained_by: [A-PROF-1, A-PRM-1, M-PRT-1]
design: [DLG-PRINT-01.E3, DLG-PRINT-01.E4, DLG-PRINT-01.S2, DLG-PRINT-01.S3, UXR-PRINT-001]
requires: [R-PRT-001]
hash: 8f1ea600204b
pins: [specification@0.5.0]
---

C1: A-PROF-1 MUST give each shipped printer these clearances in mm: printer.slip = 0.2 per side, printer.clear = 0.25 per side, printer.run = 0.22 per side, printer.hinge = 0.4 per side, and printer.press = 0.05 of interference on the diameter.
C2: A-PROF-1 MUST map the preset Tight to printer.press, Normal to printer.slip and Loose to printer.hinge.
C3: A-PRM-1 MUST expose printer.slip, printer.clear, printer.run, printer.hinge, printer.press and printer.nozzle of the chosen printer to every expression, as read-only parameters of scope Printer.
C4: A-PRM-1 MUST re-evaluate every expression that uses a printer.* name when the project's printer or its clearances change.
C5: A-PRM-1 MUST report "No printer chosen" on an expression that uses a printer.* name while the project has no printer, and keep the last good value.
C6: A-PROF-1 MUST save changed clearances of a shipped or space profile as a copy owned by the member, leaving the original and every other profile unchanged.
C7: A-PROF-1 MUST accept clearances from 0 to 2 mm and refuse others, naming the allowed range.
C8: A-PROF-1 MUST keep with each clearance where it came from: "default", "edited" or "Test fit", with the date for the last two.
V1: Expressions follow the chosen printer, edits stay with one printer, and values outside the range are refused.
<!-- file: TC-1.md -->
---
id: TC-1
title: Default gaps and presets
verifies: [C1, C2]
---

GoogleTest.

**Given** the Prusa MK4 profile,
**when** its clearances and presets are read,
**then** slip = 0.2, clear = 0.25, hinge = 0.4, press = 0.05, and Tight, Normal and Loose return press, slip and hinge.
<!-- file: TC-2.md -->
---
id: TC-2
title: Expressions follow the printer
verifies: [C3, C4]
---

GoogleTest.

**Given** a project with the MK4 and a parameter `bore = 22 - printer.press`, and a second profile with press = 0.12,
**when** `bore` is read, then the second printer is chosen,
**then** `bore` is 21.95, then 21.88; setting `printer.press = 0.3` from the project is refused as read-only.
<!-- file: TC-3.md -->
---
id: TC-3
title: No printer
verifies: [C5]
---

GoogleTest.

**Given** `gap = printer.slip` evaluated to 0.2,
**when** the project's printer is removed,
**then** `gap` keeps 0.2 and carries the message "No printer chosen".
<!-- file: TC-4.md -->
---
id: TC-4
title: Editing makes a copy for one printer
verifies: [C6, C7, C8]
---

Qt Test.

**Given** the picker on the shipped MK4,
**when** the test clicks Edit clearances, types 2.5, then 0.15 for Normal and saves,
**then** 2.5 is refused with "Enter a gap between 0 and 2 mm"; a member-owned MK4 has slip 0.15 marked "edited" with today's date; the shipped MK4 and the P1S still have 0.2.
<!-- file: prose.md -->
**Requirement.** Every printer has five gaps, usable by name in any number field:

| Name | Preset | Value | For |
|---|---|---|---|
| `printer.press` | Tight | 0.05 mm smaller on the diameter | press fits, such as a bearing |
| `printer.slip` | Normal | 0.2 mm per side | sliding fits |
| `printer.run` | — | 0.22 mm per side | running fits, such as a shaft that turns (R-FEAT-023) |
| `printer.hinge` | Loose | 0.4 mm per side | hinges and springs printed in place |
| `printer.clear` | — | 0.25 mm per side | parts that drop in, such as a bin in its baseplate |

`printer.nozzle` is also available. They are read-only inside a project; when the printer or its gaps change, everything that uses them follows. Without a printer, the field says "No printer chosen" and keeps its last value. Gaps are changed in the printer profile, between 0 and 2 mm; changing a shipped or shared profile makes the member's own copy. Each value remembers whether it is the default, was edited, or came from a test fit.

**Rationale.** The values come from the tutorials: 0.2 (SRC-19#p15, SRC-27#p7), 0.25 (SRC-25#p7), 0.4 print-in-place (SRC-24#p9), and a 22 mm bearing in a 21.95 mm bore (SRC-27#p15). The sources name `printer.slip`, `printer.press`, `printer.clear` and `printer.nozzle`; the name `printer.hinge`, the `printer.run` value and the 0–2 mm range are assumed. The bearing value is a difference in diameter; the others are per side.

**Verification.** GoogleTest evaluates expressions against two profiles; Qt Test edits a value in the dialog.
