---
id: SCR-MACH-05
title: Casting
status: active
version: 0.1.0
rev: 0
maturity: draft
area: MACH
serves: [F-MACH-5]
satisfies: [F-MACH-5.AC1, F-MACH-5.AC2, F-MACH-5.AC3, F-MACH-5.AC4, F-MACH-5.AC5, F-MACH-5.AC6, F-MACH-5.AC7, F-MACH-5.AC8]
source: [SRC-22#p9, SRC-22#p10, SRC-22#p11, SRC-22#p12, SRC-22#p16]
hash: f20331860b94
pins: [definition@0.2.0]
---

E1: State switch | the cast part | "Finished · Pattern · As-cast"; each has its own colour and word in the view
E2: Make pattern | — | "Metal" ("A356 aluminium"), "Mould" ("Green sand"), "Parting face", and an arrow for the pull direction
E3: Draft check | pattern faces | green "Comes out cleanly", amber "Might drag", red "Will tear the sand", each with a hatch; "Add draft to red faces" with "2°"
E4: Lift animation | — | a pattern lifting out of sand, shown on hover of a colour
E5: Machining allowance | marked faces | list with "Allowance 2 mm"; "Small holes: Cast solid, drill later (under Ø12)"
E6: Shrink | metal list | "A356: 1.3 %", its source, and "Use our measured value"
E7: Core check | holes across the pull | per hole "Drill after casting" or "Sand core", with "A core is extra work; a small hole is quicker to drill"
S1: state wrong face: the parting face is not flat → "Pick a flat face"
S2: state blocked edit: a pattern or as-cast face is dragged or edited → "Change the finished part; the pattern follows" with "Go to Finished"
S3: state no metal value: the metal has no shrink value → "No sourced value · Type your own"
S4: state mirrored copy: → amber "This mirrored copy needs its own pattern. Turn it round instead?" with "Rotate copy" and "Keep mirror"
I1: entry: select a part ▸ "Casting" ▸ "Make pattern" (with the Casting tool set)
I2: the five steps are listed as a step card and tick off
I3: the switch changes what is shown, never what is stored
A1: states differ in colour, word and hatching; the animation is replaced by two pictures with reduced motion
<!-- file: prose.md -->
The main risk in casting is editing the wrong body (SRC-22#p20). The switch says which state is on screen, and two of the three cannot be edited.
