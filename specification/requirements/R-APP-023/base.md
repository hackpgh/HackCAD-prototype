---
id: R-APP-023
title: Hints for eccentric spacers and belt tension
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 23
source: [F-APP-4.AC6, F-APP-4.C6, F-APP-4.C7, SRC-27#p11, SRC-27#p13, SRC-18#p37]
constrained_by: [A-HELP-1]
design: [SCR-HELP-01.S5, SCR-HELP-01.A2]
requires: [R-APP-016]
hash: 9ad7d3babaf1
pins: [specification@0.20.18]
---

C1: A-HELP-1 MAY show, when a V-wheel kit with eccentric spacers is inserted or selected, an animation of the spacer turning until the wheel closes the gap to the rail.
C2: A-HELP-1 MAY show, when an idler's tension slot is made or selected, a note on setting belt tension, with a link to a help topic on the twang test.
C3: A-HELP-1 MUST show the first and last picture side by side instead of the animation when the system asks for reduced motion.
C4: A-HELP-1 MUST ship the animation and the topic with the app.
V1: Inserting the V-wheel kit in guided mode shows the animated hint.
<!-- file: TC-1.md -->
---
id: TC-1
title: Spacer animation
verifies: [C1, C3, C4]
---

Qt Test, shell, network blocked.

**Given** guided mode on and a project with a 2040 rail.
**When** a V-wheel kit is dropped on the rail, first with normal and then with reduced motion.
**Then** the hint bar shows a picture that changes over time in the first case, and two still pictures in the second.
<!-- file: TC-2.md -->
---
id: TC-2
title: Tension note
verifies: [C2, C4]
---

Qt Test, shell, network blocked.

**Given** guided mode on and an idler end with a tension slot.
**When** the slot is selected and the link in the note is clicked.
**Then** the note mentions belt tension and the help topic "Twang test" opens.
<!-- file: prose.md -->
**Requirement.** Two hints explain things that cannot be seen in a model. With V-wheels, a short animation shows an eccentric spacer being turned until the wheel touches the rail. With an idler's tension slot, a note says how to tension the belt and links to the twang test: pluck the belt and listen. If the system asks for reduced motion, two still pictures replace the animation. Both are included in the app and work offline. They follow the same fading rules as other hints.

Both are Could items (UF-21, UF-22) and the first to be cut if time is short.

**Rationale.** The camera slider review found that members did not know why one side of the wheels has odd spacers, or how tight a belt should be.

**Verification.** Qt Test with the slider's parts.
