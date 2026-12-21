---
id: SCR-MODEL-09
title: Fit
status: active
version: 0.15.10
rev: 3
area: MODEL
maturity: draft
serves: [F-FEAT-8]
satisfies: [F-FEAT-8.AC1, F-FEAT-8.AC2, F-FEAT-8.AC3, F-FEAT-8.AC4]
source: [SRC-18#p26, SRC-18#p40, SRC-25#p7, SRC-27#p7, SRC-27#p15]
hash: a707a85213c5
pins: [definition@0.10.2, design@0.15.10]
refs: [SCR-MODEL-05, SCR-MODEL-12]
---

E1: Part that goes in | the picked part or body | its size only: "Ø8" for a round part, "40 × 20" for another.
E2: Fit | drop-down: Clearance, Running, Slip, Press, each with its feel ("Slip · Slides in by hand") | under it the value: "printer.slip = 0.2", or "built-in slip = 0.2" when no printer has one.
E3: Result | the size that will be made, as a sum | "Ø8 + 0.2 per side = Ø8.4"; a press fit subtracts: "Ø8 − 0.05 = Ø7.95".
E4: Gap section | a toggle button in the panel and, under it, a magnified section of the part, the wall and the gap, with its size and scale ("gap 0.2 mm per side · drawn 50:1") | opens by itself when a fit is chosen; the button closes it.
E5: Test fit | the panel's OK button | adds five test pieces of this fit, with gaps 0.05 mm apart around the current one, as a part of their own ("Test fit · Slip"), ready to print.
E6: "Which one fitted?" | a row of five gap buttons: the gaps of the last test pieces of this fit, else the five around the current gap | the picked gap is saved to the project's printer with today's date.
E7: Source line | where the value comes from | "From Prusa MK4 · tested 2026-12-20", "From Prusa MK4 · not tested on it", or "Built-in default".
S1: no printer chosen: E7 reads "Built-in default · Choose a printer".
S2: no part picked: E1 reads "Click the part that goes in"; Result, the source line and E6 stay empty and Test fit is off.
S3: shared printer profile that the member may not change: not built (the printer is the project's own copy).
I1: entry: Fit on the toolbar (3D print), with a body or a face of it selected or picked in the view; also the Part it holds field of Extrude (SCR-MODEL-05 E7), which makes a socket; and the Fit row of Edge profile (SCR-MODEL-12 E4). No hole or inserted-part menu yet.
I2: saving a test result updates every use of that fit in the project, and the hint bar says how many ("Saved 0.25 mm · 6 places updated").
A1: the size of the gap is given as text, not only in the picture.
