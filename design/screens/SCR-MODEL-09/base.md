---
id: SCR-MODEL-09
title: Fit
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
serves: [F-FEAT-8]
satisfies: [F-FEAT-8.AC1, F-FEAT-8.AC2, F-FEAT-8.AC3, F-FEAT-8.AC4]
source: [SRC-18#p26, SRC-18#p40, SRC-25#p7, SRC-27#p7, SRC-27#p15]
hash: 5f41fdaf6002
pins: [definition@0.2.0]
---

E1: Part that goes in | picked part or body | its size is shown: "608 bearing · Ø22".
E2: Fit | Clearance, Running, Slip, Press | each with its feel ("Slides in by hand") and its value ("printer.slip = 0.2").
E3: Result | the size that will be made | "Ø21.95".
E4: Gap section | magnified section of the gap with its size | opens by itself when a fit is chosen; can be closed.
E5: Test fit | button | makes a ring or peg with the same fit and opens it for printing.
E6: "Which one fitted?" | row of the test sizes after printing | saves the picked value to the printer.
E7: Source line | where the value comes from | "From Prusa MK4 · tested 3 May" or "Default, not tested on this printer".
S1: no printer chosen: E7 reads "Built-in default · Choose a printer".
S2: no part picked: "Click the part that goes in".
S3: shared printer profile that the member may not change: E6 offers "Save for this project only".
I1: entry: Fit on the toolbar or on the menu of a hole, socket or inserted part; also the Fit field of Extrude ▸ Socket and Edge profile.
I2: saving a test result updates every use of that fit in the project, and the hint bar says how many ("6 places updated").
A1: the size of the gap is given as text, not only in the picture.
<!-- file: prose.md -->
Fits are chosen by feel. The number comes from the printer and stays visible.
