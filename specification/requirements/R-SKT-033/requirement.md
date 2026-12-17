---
id: R-SKT-033
title: Guided and Standard dimension labels
status: active
version: 0.10.34
rev: 1
page: REQ.SKT
slot: reqs
order: 33
source: [F-SKT-8.C5, F-SKT-8.C6, F-SKT-8.AC6, F-SKT-8.AC7]
constrained_by: [A-REND-1, A-UI-1]
requires: [R-SKT-031, R-SKT-032]
design: [SCR-SKETCH-04.E4, SCR-SKETCH-04.E5, SCR-SKETCH-04.E6, SCR-SKETCH-04.I4, UXR-SKETCH-005]
hash: 130568ce4084
pins: [specification@0.10.28]
refs: [A-REND-1, A-UI-1]
---

C1: A-REND-1 MUST label in the Guided style with pills: name = value for a parameter, R or Ø before a radius or diameter, the group letter at the arc centre, and an = A tag on each other member of an equal group.
C2: A-REND-1 MUST label in the Standard style with plain text: the value only, with a count such as "2X R30" for equal features, and no pills, letters or tags.
C3: A-REND-1 MUST use the same lines, arrows and positions in both styles.
C4: A-UI-1 MUST offer the switch Guided · Standard in the hint bar under the viewport while a sketch is open, and apply it at once to the open sketch and to every sketch opened afterwards.
C5: A-UI-1 MUST store the style per member, and not in the project.
C6: A-UI-1 MUST start a new member with Guided when guided mode is on, and with Standard when it is off.
C7: A-UI-1 MUST show the parameter's name and value on hover in the Standard style.
C8: A-UI-1 MUST highlight the group's dimension and every = A tag of the group when any one of them is hovered.
C9: A-REND-1 MUST give every drawing sheet and export the Standard labels, whatever the member's choice is.
V1: The same sketch is read in both styles, and its exported label set is compared with the Standard one.
