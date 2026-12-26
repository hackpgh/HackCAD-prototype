---
id: F-XCH-2
title: 3MF with colours and plates
status: active
version: 0.12.1
rev: 1
page: FEAT.XCH
slot: features
order: 2
source: [SRC-15#p7, SRC-15#p18, SRC-15#p19, SRC-15#p52, SRC-15#p59, SRC-24#p24, SRC-19#p24]
requires: [F-XCH-1, F-PRT-2, F-PRT-3]
hash: 49ac93e3231e
pins: [definition@0.11.1]
refs: [UC-1]
---

G1: A multicolour print opens in the member's slicer with its colours and plates already set.
C1: A 3MF export carries the bodies, their colours and filament slots, and where each sits on the plates: one file with every plate for Bambu Studio, one file per plate for PrusaSlicer (EX-3, P3-1). Must.
C2: The file works with PrusaSlicer and Bambu Studio (EX-3). Must.
C3: The finished file can be opened in the member's slicer in the same action (EX-3). Should.
AC1: The flying toaster exports as one file that opens in Bambu Studio with both plates and all four filament slots assigned (SRC-24#p24, step 23) (UC-1).
AC2: The handheld opens in Bambu Studio from one file, and in PrusaSlicer from one file per plate, with its bodies, plate layout and colours together (SRC-19#p24, step 21) (UC-1).
AC3: An embossed word with its own colour prints in that colour without being a separate part (SRC-24#p22, step 21) (UC-1).
AC4: If no slicer is found, the file is still saved and the member is told where it is (UC-1).
AC5: A face given its own filament in slots 1 to 16 is painted in that colour; a face in a higher slot keeps the slot of its body, and the export says so (UC-1).
