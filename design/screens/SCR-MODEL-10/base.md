---
id: SCR-MODEL-10
title: Split, Lip and Two-part enclosure
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
serves: [F-FEAT-7, F-FEAT-4 (E6 E7 E8 S3), F-FEAT-12 (E9)]
satisfies: [F-FEAT-7.AC1, F-FEAT-7.AC3, F-FEAT-7.AC5, F-FEAT-4.AC5, F-FEAT-12.AC5]
source: [SRC-16#p21, SRC-18#p25, SRC-18#p33, SRC-19#p15, SRC-24#p12]
hash: 008588a388ac
pins: [definition@0.2.0]
---

E1: Bodies | picked bodies | bodies that share a shell are offered together: "Outer + liner, both".
E2: Split at | plane or flat face, with an offset | the plane starts in the middle of the body and can be dragged.
E3: Join with | None, Alignment pins, Dovetails, Screw bosses | pins and bosses can be used together.
E4: Number and size | of pins, dovetails or bosses; screw size for bosses | defaults 3 pins and M2 bosses.
E5: Clearance | fit name and value | from the printer.
E6: Enclosure: Wall | value | Two-part enclosure only.
E7: Enclosure: Split at | height | Two-part enclosure only.
E8: Enclosure: Lip | Lip and groove with Clearance; which half carries the lip | Two-part enclosure only.
E9: Lip tool | Body with lip, Body with groove, Clearance | for two bodies that are already split.
S1: the plane misses the body: red plane, "The plane does not cross this body".
S2: no room for pins: the pins concerned are red, "Not enough material for this pin · Move it or use a smaller one".
S3: enclosure preview: the upper half is lifted so that the lip can be seen.
I1: entry: Split, Lip or Two-part enclosure on the toolbar.
I2: pins and bosses can be dragged along the cut face.
I3: committing the enclosure adds a group "Two-part enclosure" to the history with Shell, Split and Lip inside it.
A1: the two resulting bodies are named and announced ("Front shell and Back shell").
<!-- file: prose.md -->
Split divides a body; the enclosure runs the whole sequence for a case. Both use the same fields for joining the halves.
