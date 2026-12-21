---
id: UC-ASM-02
title: Build and check a large assembly
status: active
version: 0.1.0
rev: 0
maturity: draft
area: ASM
persona: [all]
serves: [F-ASM-1, F-ASM-3]
realizes: [F-ASM-1.UC-1, F-ASM-1.UC-2, F-ASM-3.UC-1]
satisfies: [F-ASM-1.AC1, F-ASM-1.AC2, F-ASM-1.AC3, F-ASM-1.AC4, F-ASM-3.AC1, F-ASM-3.AC2]
screens: [SCR-ASM-01, SCR-ASM-02]
source: [SRC-22#p16, SRC-19#p22, SRC-23#p16]
hash: b2742e9708f8
pins: [definition@0.3.0, design@0.4.8]
---

G1: Group parts, keep the view quick, and find clashes.
P1: The parts exist in the project or the library.
T1: The member clicks New sub-assembly in the Assembly workspace.
S1: The member names the group Gantry and drags in the side plate twice, turning the second with Rotate copy (SCR-ASM-01).
S2: The member joins the beam with Fixed joints and the whole group to the rails with one Slider.
S3: The member folds the group; it is drawn in simplified form while other work goes on.
S4: The member clicks Explode and drags the slider to see the build order (SCR-ASM-02).
S5: The member clicks Interference and reads the overlaps and the tightest gap.
X1: S1 — the group would contain itself → "Gantry is already inside this group" and the drag is cancelled.
X2: S5 — parts overlap → each pair is listed with the volume, and clicking one shows the overlap in red with hatching.
X3: S5 — an overlap is a press fit → it is listed under Intended fits, not as a problem.
O1: The sub-assembly is stored; interference results are shown with the time they were checked.
<!-- file: prose.md -->
Based on the cast-frame gantry and the handheld's final check.
