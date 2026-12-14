---
id: DLG-WOOD-02
title: Turning template
status: active
version: 0.1.0
rev: 0
maturity: draft
area: WOOD
serves: [F-WOOD-5]
satisfies: [F-WOOD-5.AC3, F-WOOD-5.AC4]
source: [SRC-26#p8]
hash: 7e358bc1d8be
pins: [definition@0.2.0]
---

E1: Scale | — | fixed at "1:1"
E2: Paper | — | "Letter, tiled", "Tabloid, tiled"; the line "2 pages"
E3: Station table | the profile | distance from the top and diameter of each station
E4: Page preview | — | pages with overlap marks and the check square
E5: Print and Save PDF | — | buttons
S1: state reminder: after Print → "In the print window choose Actual size, not Fit to page. Then measure the 1 in square." with "Continue"
I1: entry: select the turned part ▸ "Drawing" ▸ "Turning template"
I2: Continue → opens the system's print window
A1: the reminder has the focus and is read out
<!-- file: prose.md -->
The reminder comes before the print window, the only place where scaling can go wrong.
