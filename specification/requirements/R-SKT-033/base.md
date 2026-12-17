---
id: R-SKT-033
title: Guided and Standard dimension labels
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 33
source: [F-SKT-8.C5, F-SKT-8.C6, F-SKT-8.AC6, F-SKT-8.AC7]
constrained_by: [A-REND-1, A-UI-1]
requires: [R-SKT-031, R-SKT-032]
design: [SCR-SKETCH-04.E4, SCR-SKETCH-04.E5, SCR-SKETCH-04.E6, SCR-SKETCH-04.I4, UXR-SKETCH-005]
hash: adb0cbeb626c
pins: [specification@0.10.28]
---

C1: A-REND-1 MUST label in the Guided style with pills: name = value for a parameter, R or Ø before a radius or diameter, the group letter at the arc centre, and an = A tag on each other member of an equal group.
C2: A-REND-1 MUST label in the Standard style with plain text: the value only, with a count such as "2X R30" for equal features, and no pills, letters or tags.
C3: A-REND-1 MUST use the same lines, arrows and positions in both styles.
C4: A-UI-1 MUST offer the switch Guided · Standard at the bottom left of the viewport, and apply it to every open sketch at once.
C5: A-UI-1 MUST store the style per member, and not in the project.
C6: A-UI-1 MUST start a new member with Guided when guided mode is on, and with Standard when it is off.
C7: A-UI-1 MUST show the parameter's name on hover in the Standard style.
C8: A-UI-1 MUST highlight the group's dimension and every = A tag of the group when any one of them is hovered.
C9: A-REND-1 MUST give every drawing sheet and export the Standard labels, whatever the member's choice is.
V1: The same sketch is read in both styles, and its exported label set is compared with the Standard one.
<!-- file: TC-1.md -->
---
id: TC-1
title: One corner group in two styles
verifies: [C1, C2]
---

Framework: Qt Test.

**Given** a 240 × 105 outline with the top corners at r_corner = 12 and the bottom ones at 30.

**When** the labels are read in Guided and in Standard.

**Then** Guided has the pill "r_corner = R12" with the letter A, one "= A" tag, "R30" with the letter B, and one "= B" tag; Standard has "2X R12", "2X R30" and no tags.
<!-- file: TC-2.md -->
---
id: TC-2
title: Nothing moves
verifies: [C3, C4]
---

Framework: Qt Test.

**Given** the same sketch and a second open sketch.

**When** the switch is clicked.

**Then** every dimension line, arrow and leader has the same end points as before, and the second sketch has changed style as well.
<!-- file: TC-3.md -->
---
id: TC-3
title: Per member
verifies: [C5, C6]
---

Framework: Qt Test.

**Given** a new member with guided mode on and another with it off.

**When** both open the project, and the first one switches to Standard.

**Then** they begin with Guided and Standard; afterwards the project file is unchanged, and the second member's setting too.
<!-- file: TC-4.md -->
---
id: TC-4
title: Hover
verifies: [C7, C8]
---

Framework: Qt Test.

**Given** a rectangle with r_side = 8 on all four corners.

**When** one "= A" tag is hovered in Guided, and then "4X R8" in Standard.

**Then** the R8 pill and all three tags have the highlight state; then the tooltip reads "r_side = 8 mm".
<!-- file: TC-5.md -->
---
id: TC-5
title: Exports are Standard
verifies: [C9]
---

Framework: GoogleTest.

**Given** a member whose style is Guided.

**When** the label set for an export is requested.

**Then** it equals the Standard set of the first test.
<!-- file: prose.md -->
**Requirement.** There are two ways to label the same dimensions. Guided, for new members, uses highlighted pills with the name and the number ("r_corner = R12"), puts the group letter at the arc's centre, and marks the other equal corners "= A". Standard is plain drafting text: "R12", or "2X R30" for two equal features; names appear on hover. Lines, arrows and positions are the same in both, so switching moves nothing.

The Dimensions switch is at the bottom left of the viewport. The choice belongs to the member, not to the project. It starts as Guided when guided mode is on and as Standard when it is off. Hovering an = A tag, or the dimension itself, lights up the whole group. Drawings and exports always use Standard.

**Rationale.** Beginners need to see where a number comes from; experienced members find the same information in the way. Because only the labels differ, two people can look at one sketch and mean the same thing.

**Verification.** The same sketch is read in both styles, and its exported label set is compared with the Standard one.

- TC-1 (Qt Test): One corner group in two styles.
- TC-2 (Qt Test): Nothing moves.
- TC-3 (Qt Test): Per member.
- TC-4 (Qt Test): Hover.
- TC-5 (GoogleTest): Exports are Standard.
