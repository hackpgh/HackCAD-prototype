---
id: R-APP-907
title: Window pictures are compared with accepted baselines
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 907
source: [ADR-7.D1, A-TEST-1.K2, A-TEST-1.K3, SRC-29#p7]
constrained_by: [A-TEST-1, A-REND-1]
requires: [R-APP-906]
hash: 20e8f43f6fe7
pins: [specification@0.5.0]
---

C1: A-TEST-1 MUST save a PNG of the whole window after each step, 1440 × 900 pixels at scale 1 with animations off, with the pixels of the 3D view taken from A-REND-1
C2: A-TEST-1 MUST compare the picture only with `tests/acceptance/baselines/<os>/<tutorial>.<nn>.png` of the same operating system
C3: A-TEST-1 MUST fail a step when more than 0.1% of pixels differ by more than 8 of 255 in any channel, or when the sizes differ
C4: A-TEST-1 MUST keep the new picture, the baseline and a difference picture when a step differs, and offer them as downloads of the CI run
C5: A-TEST-1 MUST report a step without a baseline as `not accepted`, keep its picture, and not fail the step for that reason
C6: A-TEST-1 MUST write baselines only through `tools/baselines.py accept <step> --os <os> --from <folder>`
C7: A-TEST-1 MUST refuse to accept a step whose state checks failed
C8: A-TEST-1 MUST describe the accept command in the README of the code repository
V1: Shifting one toolbar button by 10 pixels fails the step and leaves three pictures; the first run without baselines passes and lists every step as not accepted
<!-- file: TC-1.md -->
---
id: TC-1
title: Tolerance decides pass or fail
verifies: [C2, C3]
---

**Given** a 1440 × 900 baseline (1,296,000 pixels) and copies with 1,296 pixels changed by 20, with 1,297 pixels changed by 20, with every pixel changed by 8, and one sized 1440 × 899 (Qt Test of the compare function).
**When** each copy is compared with the baseline.
**Then** the first and third pass, the second fails with `0.1%`, and the fourth fails naming both sizes.
<!-- file: TC-2.md -->
---
id: TC-2
title: The 3D view is in the picture
verifies: [C1]
---

**Given** a project with one box in view, filling the centre.
**When** the window is captured.
**Then** the PNG is 1440 × 900, the pixel at the centre of the viewport has the box's colour and not the empty background, and two captures in a row are identical.
<!-- file: TC-3.md -->
---
id: TC-3
title: A difference leaves evidence
verifies: [C4]
---

**Given** an accepted baseline for `S7.01` on Linux and a build in which one toolbar button has moved 10 pixels.
**When** the step runs in CI.
**Then** it fails, and the run offers `S7.01.new.png`, `S7.01.baseline.png` and `S7.01.diff.png`, with the button's old and new place marked in the last one.
<!-- file: TC-4.md -->
---
id: TC-4
title: First run and accepting
verifies: [C5, C6, C7, C8]
---

**Given** no baseline for `S7.01` on Linux, and the output folder of a run whose state checks passed.
**When** the step runs, then the accept command runs on that folder, then the step runs again; and the command is tried on a step whose state checks failed.
**Then** the first run passes and lists `S7.01 not accepted`; the command writes `tests/acceptance/baselines/linux/S7.01.png`; the second run compares and passes; the last command exits with an error and writes nothing; the README contains the accept command.
<!-- file: prose.md -->
**Requirement.** After each scripted step the harness saves a picture of the window, with the 3D view included. The window is always 1440 × 900 at a scale of 1, in the light theme, with animations and the text cursor off. If the step has an accepted baseline for that operating system, the two are compared: a pixel counts as different when any colour channel differs by more than 8 of 255, and the step fails when more than 0.1% of pixels differ. The run then keeps the new picture, the baseline and a picture of the differences.

If there is no baseline yet, the step does not fail for that reason; it is listed as "not accepted" and its picture is kept. A person accepts a picture with one command, `python3 tools/baselines.py accept S7.01 --os linux --from <folder>`, which copies it into the repository, where the change is seen in review. Nothing accepts pictures automatically, and the tutorial pictures are never used.

**Rationale.** The app's own earlier look is the only fair thing to compare with; the tutorial pictures are drawings (plan section 0). Baselines are kept per system because fonts and graphics drivers differ. Accepting from a downloaded CI folder lets a Mac user accept the Windows picture. A plain Qt window grab misses a 3D view drawn on its own surface, so the view is read back from the renderer and placed in the picture. Size, tolerance, file names and the command are assumed.

**Verification.** Small changes inside the tolerance pass and larger ones fail, with all three pictures kept. Missing baselines are listed. Only the accept command changes a baseline.
