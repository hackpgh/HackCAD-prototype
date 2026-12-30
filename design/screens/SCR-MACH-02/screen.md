---
id: SCR-MACH-02
title: Tolerance and fit
status: active
version: 0.17.4
rev: 2
maturity: draft
area: MACH
serves: [F-MACH-2]
satisfies: [F-MACH-2.AC1, F-MACH-2.AC2, F-MACH-2.AC3, F-MACH-2.AC4]
source: [SRC-16#p24, SRC-22#p8]
hash: ca928bb406e5
pins: [definition@0.12.4, design@0.17.4]
---

E1: Tolerance type | the size that is chosen, by its face, its label in the view, or the lists of parts and sizes above | "None", "±", "Plus and minus", "Limits", "Fit"
E2: Value fields | — | one or two numbers or formulas: "±", or "Upper" and "Lower", or "Largest" and "Smallest"; the line "21.95 to 22.05"
E3: Fit list | size and type of the geometry | rows by purpose, from loose to fixed: "Sliding · H7/g6", "Locating · H7/h6", "Press · H7/p6"; each with a one-line use
E4: Code fields | — | "Hole" and "Shaft", each a list of the codes in the table, for those who know; below the fit list
E5: Result | — | "Hole 22.000 to 22.021 mm", "Shaft 21.980 to 21.993 mm" and "Gap 0.007 to 0.041 mm"; an overlap is named as such; above the fit list, so that it is in sight while a row is chosen; on hover the standard and its edition
E6: Gap picture | a pair | hole and shaft in section, the gap magnified
S1: state out of range: the size is outside the tables → "Fits cover sizes above 0 and up to 120 mm" and the typed types remain
S2: state error: the upper limit is below the lower → red, "The larger size goes on top"
S3: state not round: the dimension is not a diameter → "Fit" is grey, "Fits are for holes and shafts"
S4: state own values: typed values stand in place of those of a fit → "Your own values: H7 is +0.021 / 0.000" and "Back to H7"
I1: entry: the tool "Tolerance", with the bore that is selected; or "Tolerance…" in the menu of a dimension in a sketch; or "Tolerance in the model…" beside a dimension of a sheet that comes from the model
I2: choose a row → the label on the model changes at once, such as "Ø22 H7"
I3: Enter commits and the tool stays for the next size; Esc restores the former tolerance, and once more ends the tool
A1: every row is read with purpose, code and limits
