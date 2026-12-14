---
id: SCR-MACH-03
title: "Hole wizard: threads and screws"
status: active
version: 0.1.0
rev: 0
maturity: draft
area: MACH
serves: [F-MACH-3]
satisfies: [F-MACH-3.AC1, F-MACH-3.AC2, F-MACH-3.AC3]
source: [SRC-16#p24, SRC-20#p11]
hash: f33b2357db94
pins: [definition@0.2.0]
---

E1: Type | — | "Clearance", "Tapped", "Counterbored", "Countersunk" as pictures in section
E2: Standard | — | "Metric", "UNC", "UNF"; the project's units choose the first
E3: Size | thread table | "M5 × 0.8", "#10-24", "1/4-20"
E4: Depth | — | "Through" or a thread depth
E5: Result | — | "Tap drill 4.2 mm, 12.4 deep" or "Hole 5.5, head 10"
E6: Closeness | clearance holes | "Close", "Normal", "Loose" with the diameter
S1: state too deep: the drill would leave the part → amber, "The drill comes out the other side · Make it a through hole?"
S2: state own size: a value was typed over → "own size", with "Back to standard"
I1: entry: H, or "Hole"; the screw sizes follow the plain hole's fields
I2: click points on the face → a hole at each
A1: section pictures have text names
<!-- file: prose.md -->
Adds the wall charts to the hole tool; placing and patterning holes stay as they are for every project type.
