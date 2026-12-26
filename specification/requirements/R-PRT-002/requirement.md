---
id: R-PRT-002
title: Printer clearances by name
status: active
version: 0.20.1
rev: 1
page: REQ.PRT
slot: reqs
order: 2
source: [F-PRT-1.C3, F-PRT-1.C4, F-PRT-1.AC4, F-PRT-1.AC5]
constrained_by: [A-PROF-1, A-PRM-1, M-PRT-1]
design: [DLG-PRINT-01.E3, DLG-PRINT-01.E4, DLG-PRINT-01.S2, DLG-PRINT-01.S3, UXR-PRINT-001]
requires: [R-PRT-001]
hash: e2fb476cf539
pins: [specification@0.21.1]
refs: [A-PRM-1, A-PROF-1]
---

C1: A-PROF-1 MUST give each shipped printer these clearances in mm: printer.slip = 0.2 per side, printer.clear = 0.25 per side, printer.run = 0.22 per side, printer.hinge = 0.4 per side, and printer.press = 0.05 of interference on the diameter.
C2: A-PROF-1 MUST map the preset Tight to printer.press, Normal to printer.slip and Loose to printer.hinge.
C3: A-PRM-1 MUST expose printer.slip, printer.clear, printer.run, printer.hinge, printer.press and printer.nozzle of the chosen printer to every expression, as read-only parameters of scope Printer.
C4: A-PRM-1 MUST re-evaluate every expression that uses a printer.* name when the project's printer or its clearances change.
C5: A-PRM-1 MUST report "No printer is chosen" on an expression that uses a printer.* name while the project has no printer, and keep the last good value.
C6: A-PROF-1 MUST save changed clearances of a shipped or space profile as a copy owned by the member, leaving the original and every other profile unchanged.
C7: A-PROF-1 MUST accept clearances from 0 to 2 mm and refuse others, naming the allowed range.
C8: A-PROF-1 MUST keep with each clearance where it came from: "default", "edited" or "Test fit", with the date for the last two.
V1: Expressions follow the chosen printer, edits stay with one printer, and values outside the range are refused.
