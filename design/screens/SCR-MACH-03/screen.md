---
id: SCR-MACH-03
title: "Hole wizard: threads and screws"
status: active
version: 0.17.4
rev: 2
maturity: draft
area: MACH
serves: [F-MACH-3]
satisfies: [F-MACH-3.AC1, F-MACH-3.AC2, F-MACH-3.AC3]
source: [SRC-16#p24, SRC-20#p11]
hash: fd7a4f6ba8b8
pins: [definition@0.12.4, design@0.17.4]
refs: [SCR-MODEL-08]
---

E1: Type | — | "Simple" (a clearance hole), "Tapped", "Counterbore", "Countersink" as pictures in section, among the types of SCR-MODEL-08
E2: Standard | — | "Metric", "UNC", "UNF"; the project's units choose the first; hidden for an insert
E3: Size | thread table | "M5 × 0.8", "#10-24", "1/4-20", and Custom for a hole without a screw
E4: Depth | — | "Through" or a depth; for a tapped hole the depth of the thread
E5: Result | — | "Tap drill 4.2 mm, 12.4 mm deep" or "Hole 5.5 mm, head 10 mm, 5 mm deep"; the share of thread and the standard it is from show on hover
E6: Closeness | clearance holes | "Close · Ø5.3 mm", "Normal · Ø5.5 mm", "Loose · Ø5.8 mm"; in inches with the drill's name, "Normal · #2 (0.221 in)"
S1: state too deep: the drill with its point would leave the part, or less than 1 mm of it → amber, "The drill comes out the other side." or "The drill leaves less than 1 mm below it.", with the button "Make it a through hole"; OK still works
S2: state own size: a value was typed over → "own size · standard 10 mm" below the sizes, with "Back to standard"
I1: entry: H, "Hole", or "Hole wizard" of a machining project, which opens the same panel with Tapped chosen
I2: click points on the face → a hole at each
A1: section pictures have text names
