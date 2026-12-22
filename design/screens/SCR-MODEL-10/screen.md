---
id: SCR-MODEL-10
title: Split, Lip and Two-part enclosure
status: active
version: pending
rev: 3
area: MODEL
maturity: draft
serves: [F-FEAT-7, F-FEAT-4 (E6 E7 E8 S3), F-FEAT-12 (E9)]
satisfies: [F-FEAT-7.AC1, F-FEAT-7.AC3, F-FEAT-7.AC5, F-FEAT-4.AC5, F-FEAT-12.AC5]
source: [SRC-16#p21, SRC-18#p25, SRC-18#p33, SRC-19#p15, SRC-24#p12]
hash: 2ad0b38bf565
pins: [definition@0.11.2]
refs: [R-FEAT-034]
---

E1: Bodies | picked bodies | bodies that share a shell are offered together: "Outer + liner, both".
E2: Split at | plane or flat face, with an offset | the plane starts in the middle of the body and can be dragged.
E3: Join with | None, Alignment pins, Dovetails, Screw bosses | one of them is chosen in the panel (the core takes pins and bosses together).
E4: Number and size | of pins, dovetails or bosses; screw size for bosses | defaults 3 pins and M2 bosses.
E5: Clearance | value, or "Slip fit of the printer" | from the printer unless a value is set.
E6: Enclosure: Wall | value | Two-part enclosure only.
E7: Enclosure: Split at | height | Two-part enclosure only.
E8: Enclosure: Lip | which half carries the lip, Back half or Front half, with Clearance | Two-part enclosure only; the other half gets the groove.
E9: Lip tool | the split, or "Two bodies you click", its wall, which half carries the lip, Clearance | for two bodies that are already split; the other half gets the groove. With two bodies, Wall and Lip on are hidden: the first body clicked or selected gets the lip, the second the groove, and the wall is measured along the seam (R-FEAT-034); the hint bar asks for each in turn.
S1: the plane misses the body: the ghost is red and the panel says "The plane does not cross this body".
S2: no room for pins: the ghost is red and the panel names each pin or boss concerned, "Not enough material for pin 1 and pin 2. Move them, use smaller pins or screws, or fewer."
S3: enclosure preview: the upper half is lifted so that the lip can be seen.
I1: entry: Split on the toolbar; its panel offers Split a body, Two-part enclosure or Lip on a split.
I2: pins and bosses can be dragged along the cut face.
I3: committing the enclosure adds a group "Two-part enclosure" to the history with Shell, Split and Lip inside it.
A1: the two resulting bodies are named and announced ("Front shell and Back shell").
