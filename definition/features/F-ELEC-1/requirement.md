---
id: F-ELEC-1
title: KiCad board link
status: active
version: 0.2.0
rev: 0
page: FEAT.ELEC
slot: features
order: 1
source: [SRC-15#p7, SRC-15#p20, SRC-15#p45, SRC-15#p61, SRC-16#p22, SRC-19#p4, SRC-19#p5]
requires: [F-XCH-3, F-LIB-2, F-ASM-2, F-ELEC-2]
hash: 12c72bc08a73
pins: [definition@0.12.1]
---

G1: A member whose board is designed in KiCad and made by a fab house wants a case that keeps matching the board, without re-importing or re-measuring it after each revision.
C1: Must: a KiCad board file becomes a read-only reference board in the project, with its outline, holes, component bodies and connector positions (EL-1).
C2: Must: when the KiCad file changes, the board in the project updates and the member is told what changed (EL-1).
C3: Must: joints, openings and positions that rely on the board's holes and connectors survive a board revision.
C4: Must: the current and the previous major version of KiCad are supported, and a STEP export of the board is accepted as the fallback.
C5: Must: a member can turn the linked board into an independent, editable copy that no longer follows KiCad.
AC1: After `pocket-arcade.kicad_pcb` is linked, the project holds a board whose outline, holes and parts match the KiCad file to within 0.01 mm, and it can be used for the case like a drawn board (UC-1) (SRC-19#p5, step 2b).
AC2: The linked board is marked as coming from KiCad, and an attempt to change it in the project is refused with a reason (UC-1).
AC3: After two parts are moved and the file is saved in KiCad, the project shows the new positions without a re-import and reports "2 parts moved" (UC-2) (SRC-19#p5, step 2b).
AC4: After a connector moves in KiCad, the case opening made for it moves by the same distance, and joints on the board's holes are still attached (UC-2).
AC5: A file from a KiCad version that is not supported is refused with advice to link a STEP export instead (UC-1).
AC6: After a member makes a copy, the copy can be edited and a later save in KiCad leaves it unchanged (UC-3).
AC7: When the KiCad file is missing, the project still opens with the last loaded board and says that the file cannot be found (UC-2).
N1: Gerber and Excellon export are not planned (EL-4, Won't).
