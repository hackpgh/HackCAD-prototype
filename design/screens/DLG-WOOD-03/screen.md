---
id: DLG-WOOD-03
title: Plan set
status: active
version: pending
rev: 3
maturity: draft
area: WOOD
serves: [F-WOOD-7]
satisfies: [F-WOOD-7.AC4, F-WOOD-7.AC5, F-WOOD-7.AC6]
source: [SRC-15#p11, SRC-16#p20, SRC-26#p18]
hash: 50278afcde87
pins: [definition@0.12.4]
refs: [SCR-WOOD-04]
---

E1: Sheets | — | tick list: "Overall", "Exploded", one per part that is cut, "Joinery details" when there are joints, "Cut list", and "Sheet layout" when there are sheet parts, each with its number of pages; ticked ones are made; equal parts share one sheet
E2: Paper | — | "Letter" or "Tabloid"
E3: 1:1 templates | curved parts | tick per part, "adds 2 pages"; ticked at first; there only when a part has a curved edge
E4: Preview | — | thumbnails in order, each with the number and the name of its sheet, and the number of pages beside "Preview", such as "9 pages"
E5: Export PDF | — | default button; asks where to save, and is grey with "Tick a sheet first" while nothing is ticked
S1: state nothing to plan: → "Make a part first"
S2: state places to look at: Test fit found something → amber "2 places don't fit" with "Look first", which closes the window and opens Test fit (SCR-WOOD-04); export is still allowed
S3: state parts left out: a step of a part has failed, or a drawn part is not placed in Assembly while others are → amber "Cannot be computed, no page and not in the cut list: ‹names›" or "Not placed in Assembly, no page and not in the cut list: ‹names›"; the other sheets can be exported
I1: entry: Drawing tab ▸ "Plan set", or "Print plans" in the toolbar
I2: drag a thumbnail, or Alt with an arrow key → changes the order of the sheets; the pages of one sheet stay together
I3: the last choices are kept for the project when the file is written, as one step of Undo; Cancel keeps nothing
A1: each tick names its sheet and its number of pages
