---
id: DLG-WOOD-03
title: Plan set
status: active
version: 0.1.0
rev: 0
maturity: draft
area: WOOD
serves: [F-WOOD-7]
satisfies: [F-WOOD-7.AC4, F-WOOD-7.AC5, F-WOOD-7.AC6]
source: [SRC-15#p11, SRC-16#p20, SRC-26#p18]
hash: 1777cf21f391
pins: [definition@0.2.0]
---

E1: Sheets | — | tick list: "Overall", "Exploded", one per part, "Joinery details", "Cut list", "Sheet layout"; ticked ones are made
E2: Paper | — | "Letter" or "Tabloid"
E3: 1:1 templates | curved parts | tick per part, "adds 2 pages"
E4: Preview | — | thumbnails in order
E5: Export PDF | — | default button
S1: state nothing to plan: → "Make a part first"
S2: state places to look at: Test fit found something → amber "2 places don't fit · Look first", and export is still allowed
I1: entry: Drawing tab ▸ "Plan set", or "Print plans" in the toolbar
I2: drag a thumbnail → changes the order
I3: the last choices are kept for the project
A1: each tick names its sheet and its number of pages
<!-- file: prose.md -->
One click makes the paper for the shop; ticks take away what is not needed.
