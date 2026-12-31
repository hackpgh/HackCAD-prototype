---
id: R-WOOD-016
title: Cut list
status: active
version: pending
rev: 3
page: REQ.WOOD
slot: reqs
order: 16
source: [F-WOOD-7.C1, F-WOOD-7.AC1, F-WOOD-7.AC6, F-WOOD-2.AC3]
constrained_by: [A-WOOD-1, A-UI-1, A-XCH-1, M-STOCK-1]
design: [SCR-WOOD-08.E1, SCR-WOOD-08.E3, SCR-WOOD-08.E8, SCR-WOOD-08.S1, SCR-WOOD-08.S3, SCR-WOOD-08.I1, SCR-WOOD-08.I2, SCR-WOOD-08.I3, SCR-WOOD-08.A1]
requires: [R-WOOD-003, R-WOOD-007, R-FAB-002]
hash: e82b552f8a78
pins: [specification@0.21.1]
refs: [A-UI-1, A-WOOD-1, R-ASM-010]
---

C1: A-WOOD-1 MUST derive the cut list from the parts with the process cut each time it is needed, and never store it.
C2: A-WOOD-1 MUST group rows by stock and join parts with the same stock, size and grain into one row with a quantity, named after the first and counting as in "Leg × 4".
C3: A-WOOD-1 MUST give each row part, quantity, thickness, width, length, grain and notes, sorted by thickness, width and length from large to small, length being along the grain.
C4: A-WOOD-1 MUST add 1/4 in to the thickness and 1 in to the length as rough sizes on request, for rough boards only.
C5: A-WOOD-1 MUST list a part without stock in a group of its own with "Pick a stock".
C6: A-WOOD-1 MUST write the list as CSV in UTF-8 with a header row, one row per line, quoted where needed, and sizes both as fractions and as decimals; a project in millimetres has only the decimals.
C7: A-UI-1 MUST select the parts of a row when it is clicked, and the row when a part is selected.
C8: A-WOOD-1 MUST put an apostrophe before a text in the CSV whose first visible character is =, +, - or @, with tabs and line breaks written as spaces, so that no spreadsheet runs a name as a formula.
C9: A-WOOD-1 MUST list a panel from boards as its boards, a turned part by its blank, and each copy of a pattern.
C10: A-UI-1 MUST name below the list the parts from a stock that are made another way, those that cannot be computed, and the drawn parts that are not placed in Assembly while others are.
C11: A-WOOD-1 MUST count each part as often as it is placed, by the count of R-ASM-010, and once while nothing is placed.
V1: The tutorials' tables give the expected rows, rough sizes and CSV, and follow the model.
