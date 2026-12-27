---
id: DLG-WOOD-02
title: Turning template
status: active
version: pending
rev: 2
maturity: draft
area: WOOD
serves: [F-WOOD-5]
satisfies: [F-WOOD-5.AC3, F-WOOD-5.AC4]
source: [SRC-26#p8]
hash: b08d0548fae5
pins: [definition@0.12.3]
---

E1: Scale | — | fixed at "1:1"
E2: Paper | — | "Letter, tiled", "Tabloid, tiled"; the line "2 pages"
E3: Station table | the profile | number, distance from the top and diameter of each station; "Station", "From the top, in", "Diameter, in"
E4: Page preview | — | pages with overlap marks and the check square
E5: Print and Save PDF | — | buttons
S1: state reminder: after Print → "In the print window choose Actual size, not Fit to page. Then measure the 1 in square." with "Continue" and "Cancel"; in a project in millimetres "25 mm square"
S2: state too wide: the part does not fit across the paper → "This part is too wide for Letter paper. Choose Tabloid", and Print and Save PDF are off
I1: entry: select the turned part ▸ "Drawing" ▸ "Turning template", which is in the toolbar while there is a turned part; with one turned part nothing has to be selected
I2: Continue → opens the system's print window
A1: the reminder has the focus and is read out
