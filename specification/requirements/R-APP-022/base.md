---
id: R-APP-022
title: A 10-minute tutorial for each project type
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 22
source: [F-APP-4.AC4, F-APP-4.AC5, F-APP-4.C5, SRC-15#p2, SRC-15#p3, SRC-16#p11]
constrained_by: [A-HELP-1]
design: [SCR-SHELL-01.E10, SCR-HELP-04.S3]
requires: [R-APP-021]
hash: 5ace90420df1
---

C1: A-HELP-1 MUST ship four tutorials: phone stand (3D print), shelf (woodworking), ESP32 case (electronics) and drilled bracket (machining).
C2: A-HELP-1 MUST keep each tutorial to at most 12 steps.
C3: A-HELP-1 MUST have each tutorial include at least one sketch, one push-pull and one edit of an existing value, and end with that type's usual output: STL or 3MF, a printed plan, STL, and a PDF drawing.
C4: A-HELP-1 MUST ship everything the tutorials use inside the app, so that they run offline.
C5: A-HELP-1 SHOULD let a first-time member finish any of them within 10 minutes.
V1: CI plays all four from start to finish on the three systems.
<!-- file: TC-1.md -->
---
id: TC-1
title: All four play through
verifies: [C1, C2, C3, C4]
---

Qt Test on the three systems, with the network blocked and an empty library folder.

**Given** the four tutorial files.
**When** each is played by carrying out its steps.
**Then** all are complete; each has at most 12 steps; each feature list has at least one sketch and one push-pull, and each run contains a changed value; and the last step leaves a `.3mf` or `.stl`, a PDF plan, an `.stl` and a PDF drawing.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: Time with real members
verifies: [C5]
---

Manual, moderated at HackPGH before 1.0.

**Given** five new members per project type who have not used HackCAD.
**When** each does their type's tutorial and then models a simple part of their own.
**Then** at least 80 % finish the tutorial within 10 minutes and their own part within 15; the times and the steps where they got stuck are recorded.
<!-- file: prose.md -->
**Requirement.** Four tutorials ship with the app: a phone stand (3D print), a shelf (woodworking), an ESP32 case (electronics) and a drilled bracket (machining). Each has at most 12 steps (assumed, so that it fits in 10 minutes). Each includes a sketch, a push-pull and a change to an existing value, because these are the core of every later project. Each ends with the output that craft needs: a print file for the stand and the case, a printed plan for the shelf, and a PDF drawing for the bracket. All parts they use are included, so they run offline. A first-time member should finish one within 10 minutes.

**Rationale.** The success target is that 80 % of new members finish their first own part within 15 minutes after this tutorial (SRC-15#p3).

**Verification.** CI plays them; a moderated session at HackPGH measures the time.
