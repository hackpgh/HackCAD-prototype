---
id: R-HIST-007
title: Test naming on a corpus of real models
status: active
version: 0.2.0
rev: 0
page: REQ.HIST
slot: reqs
order: 7
requires: [R-HIST-005]
source: [F-HIST-2.AC2]
constrained_by: [A-TEST-1, A-NAME-1, A-EVAL-1, A-BLD-1]
hash: 3e10cb111700
pins: [specification@0.10.1]
---

C1: A-TEST-1 MUST hold a corpus in which each tutorial model is saved after every step that the current stage supports.
C2: A-TEST-1 MUST store with each model a list of edits to earlier values and, for every reference, where the element must lie after the edit, stated as geometry and not as a name.
C3: A-TEST-1 MUST apply each edit, rebuild, and sort every reference into right, marked, lost or wrong, where wrong means found but in another place than stated.
C4: A-TEST-1 MUST fail when one reference in the corpus is wrong.
C5: A-TEST-1 MUST fail when fewer than 95% of the edits rebuild without a failed step.
C6: A-TEST-1 MUST report, per step type and per edit, the share of each result and the difference from the last accepted run.
C7: A-BLD-1 MUST run the corpus on macOS, Linux and Windows for every change to the core, and every naming fault that is fixed MUST add its model to the corpus.
C8: A-TEST-1 MUST contain at least 200 models for release 1.0, and at least one edit of each kind (resize, divide, merge, draw again, reorder, suppress) for every step type.
V1: A deliberately broken resolver makes the corpus fail.
<!-- file: TC-1.md -->
---
id: TC-1
title: The harness catches a silent error
verifies: [C3, C4]
---

GoogleTest.

**Given** a three-model corpus and a resolver that returns the opposite edge as found for one reference.

**When** the corpus runs.

**Then** it fails, and the report names the model, the edit, the step and the two places.
<!-- file: TC-2.md -->
---
id: TC-2
title: The 95% limit
verifies: [C5, C6]
---

GoogleTest.

**Given** a corpus of 100 edits of which 5, and then 6, end with a failed step that is expected to be repairable.

**When** it runs twice.

**Then** the first run passes with 95%, the second fails with 94%, and its report shows one more failure than the last accepted run, with its step type.
<!-- file: TC-3.md -->
---
id: TC-3
title: The Gridfinity bin
verifies: [C1, C2]
---

GoogleTest corpus run.

**Given** the tutorial model of the bin, saved after each supported step, with the edits grid 42 → 50, wall 1.2 → 2, units_x 2 → 3, units_h 3 → 6 and r_cell 4 → 2.

**When** each edit is applied to each saved model.

**Then** no reference is wrong, every reference is right, and the lip lies on the outer top edge at the new height each time.
<!-- file: TC-4.md -->
---
id: TC-4
title: Coverage of the corpus
verifies: [C7, C8]
---

GoogleTest over the corpus index, in CI on three systems.

**Given** the index of models, step types and edit kinds.

**When** the check for a release build runs.

**Then** it lists each step type without one of the six edit kinds; for version 1.0 an empty list and at least 200 models are required. The CI configuration runs the corpus job on the three systems.
<!-- file: prose.md -->
**Requirement.** The corpus is a set of saved models with edits and expected results. Each tutorial model is saved after every step, as far as the current stage can build it. For each model there is a list of edits, such as "grid = 50", and for each reference the place where its face or edge must be afterwards, written as geometry ("the flat face at Z = 21"), so that the test does not trust the names it checks.

After each edit every reference is right, marked as a guess, lost, or wrong. A wrong one was found with certainty but lies elsewhere. A single wrong reference fails the build. So does a share of less than 95% of edits that rebuild without a failed step. A report shows the results per step type and what has changed since the last accepted run. The corpus runs on all three systems with every change to the core, every fixed naming fault adds its model, and it has at least 200 models by release 1.0. Each step type is covered by a resize, a divided face, a merged face, a line drawn again, a reorder and a suppressed step.

**Rationale.** The 95% target and the 200 models come from the sources (SRC-15#p3, SRC-15#p58), and the plan asks for the corpus from the first modelling stage and for fixes before new features (SRC-29#p7, SRC-29#p9). Zero silent errors is stricter than the sources and follows from the promise never to guess silently.

**Verification.** The harness is tested with a resolver that is wrong on purpose.
