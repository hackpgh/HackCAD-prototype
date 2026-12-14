---
id: SCR-MACH-02
title: Tolerance and fit
status: active
version: 0.1.0
rev: 0
maturity: draft
area: MACH
serves: [F-MACH-2]
satisfies: [F-MACH-2.AC1, F-MACH-2.AC2, F-MACH-2.AC3, F-MACH-2.AC4]
source: [SRC-16#p24, SRC-22#p8]
hash: c864cf1c2c16
pins: [definition@0.2.0]
---

E1: Tolerance type | a selected dimension | "None", "±", "Plus and minus", "Limits", "Fit"
E2: Value fields | — | one or two numbers; the line "21.95 to 22.05"
E3: Fit list | size and type of the geometry | rows by purpose: "Sliding · H7/g6", "Locating · H7/h6", "Press · H7/p6"; each with a one-line use
E4: Code fields | — | "Hole H7", "Shaft g6" for those who know
E5: Result | — | "22.000 to 22.021", and for a pair "gap 0.007 to 0.041"
E6: Gap picture | a pair | hole and shaft in section, the gap magnified
S1: state out of range: the size is outside the tables → "Fits cover 1 to 120 mm" and the typed types remain
S2: state error: the upper limit is below the lower → red, "The larger size goes on top"
S3: state not round: the dimension is not a diameter → "Fit" is grey, "Fits are for holes and shafts"
I1: entry: select a dimension, or a bore ▸ "Fit"
I2: choose a row → the label on the model changes at once, such as "Ø22 H7"
I3: Enter commits; Esc restores the former tolerance
A1: every row is read with purpose, code and limits
<!-- file: prose.md -->
Purpose first, code beside it, numbers always visible.
