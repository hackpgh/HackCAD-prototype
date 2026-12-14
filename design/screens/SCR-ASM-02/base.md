---
id: SCR-ASM-02
title: Explode and interference
status: active
version: 0.1.0
rev: 0
maturity: draft
area: ASM
kind: Panel
serves: [F-ASM-3]
satisfies: [F-ASM-3.AC1, F-ASM-3.AC2]
hash: 9f2da7c778d1
pins: [definition@0.2.0]
---

E1: Explode slider | joints | From Assembled to Exploded; parts leave along their joint directions, last-joined first
E2: Build order | joints | Numbered list that follows the slider
E3: Include reference parts | - | On by default, so that travel envelopes and cameras count
E4: Overlaps | check result | Pairs with the size of the overlap; click to zoom to it, with the overlap drawn red and hatched
E5: Intended fits | fits on features | Press fits and similar, listed apart
E6: Tightest gap | check result | "0.2 mm · Front shell to Back shell"
E7: Positions | joints | As shown, All open, or All closed
S1: state not checked: → Check button with the number of bodies
S2: state clean: → "9 bodies checked. 0 overlaps." with a check mark
S3: state overlaps: → E4 with a red triangle
S4: state out of date: a part or joint moved → "Moved since this check"
I1: entry: Explode or Interference in the toolbar
I2: While Explode is open, Space switches between assembled and exploded; elsewhere Space repeats the last tool
A1: Overlaps are read as "Wing overlaps Body left by 3.2 cubic millimetres"
<!-- file: prose.md -->
Answers two questions: in what order does it go together, and does anything hit?
