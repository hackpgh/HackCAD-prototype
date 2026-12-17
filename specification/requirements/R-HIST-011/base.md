---
id: R-HIST-011
title: Draw a picture of every step
status: active
version: 0.2.0
rev: 0
page: REQ.HIST
slot: reqs
order: 11
requires: [R-HIST-002, R-HIST-004]
source: [F-HIST-3.AC1, F-HIST-3.AC2, F-HIST-3.AC5]
constrained_by: [A-REND-1, A-EVAL-1, A-NAME-1, A-UI-1]
design: [SCR-MODEL-02.E2, SCR-MODEL-02.E7, SCR-MODEL-02.S3, SCR-MODEL-02.S4, SCR-MODEL-02.S7, UXR-MODEL-003.C1, UXR-MODEL-003.C3]
hash: 00c672f70612
pins: [specification@0.10.28]
---

C1: A-REND-1 MUST draw each step off-screen at 160 × 110 px (times the display scale), from the front-right-top 3/4 direction, using the cached shape of that step.
C2: A-REND-1 MUST fit the camera to the bounding box of the finished part and use that camera for every step of the part.
C3: A-REND-1 MUST fill in orange the faces that the step made or changed in extent, and draw the others in the neutral part colour.
C4: A-REND-1 MUST key each picture by the hash of its step, the camera and the theme, and draw it again only when the key changes.
C5: A-REND-1 MUST draw pictures only when no preview or rebuild job is running, starting with the steps visible in the bar.
C6: A-UI-1 MUST show the old picture with a spinner until the new one is ready.
C7: A-UI-1 MUST show a failed step with a red frame, a warning triangle and a cross, and steps that are not built in grey with a dashed frame.
C8: A-UI-1 MUST follow the toolbar's setting for pictures and, when they are hidden, show name and value only.
V1: The number of pictures drawn after an edit equals the number of changed steps.
<!-- file: TC-1.md -->
---
id: TC-1
title: Only changed pictures are drawn
verifies: [C4, C6]
---

GoogleTest with the off-screen renderer.

**Given** a seven-step part with all pictures drawn.

**When** step 4 (a shell) changes its wall from 2 to 1.5 mm, which leaves the bounding box as it is.

**Then** exactly four pictures are drawn (steps 4 to 7), and the old ones are returned as pending until then.
<!-- file: TC-2.md -->
---
id: TC-2
title: Orange where the change is, one camera
verifies: [C1, C2, C3]
---

GoogleTest with the off-screen renderer.

**Given** a 40 × 40 × 20 mm box with a 10 mm hole through the top as step 2 and a 30 mm high boss as step 3.

**When** the pictures are drawn at scale 1 and 2.

**Then** they are 160 × 110 and 320 × 220 px; a corner of the box lies on the same pixel in all three (± 1 px); in picture 2 more than 90% of the orange pixels lie on the hole and the top face around it.
<!-- file: TC-3.md -->
---
id: TC-3
title: Waits for rebuilds
verifies: [C5]
---

GoogleTest.

**Given** 20 steps, of which the bar shows numbers 8 to 14.

**When** a rebuild ends and another starts 5 ms later.

**Then** no picture is begun during the second rebuild; after it, steps 8 to 14 come first.
<!-- file: TC-4.md -->
---
id: TC-4
title: States and hidden pictures
verifies: [C7, C8]
---

Qt Test.

**Given** a part whose third of five steps fails.

**When** the bar is captured in colour and in grey; then Hide pictures is clicked.

**Then** step 3 has a triangle and a cross, steps 4 and 5 a dashed frame, also recognisable in grey; afterwards the bar has names and values and no pictures.
<!-- file: prose.md -->
**Requirement.** After a rebuild, each step gets a small picture of the part as it was just after that step: 160 × 110 px, seen from the front, right and above. All pictures of a part use one camera, fitted to the finished part, so they can be compared like frames of a film. Faces that the step made or changed are orange. A picture is drawn again only if its step changed, so an edit renews the pictures of that step and the later ones and no others; if the finished part changes size, the camera changes and all are renewed. Drawing waits until no rebuild or preview is running and begins with the visible steps; meanwhile the old picture stays with a small spinner. A failed step has a red frame, a triangle and a cross. Steps that are not built are grey with a dashed frame. If pictures are hidden on the toolbar, the bar shows names and values only.

**Rationale.** The evaluator already holds the shape of every step, so one small render per changed step is enough (SRC-15#p45, SRC-28#p7). The acceptance criterion that earlier pictures are not renewed applies as long as the overall size stays the same.

**Verification.** The renderer counts its pictures; a pixel test looks for orange in the right place.
