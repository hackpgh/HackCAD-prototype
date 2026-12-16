---
id: R-HIST-002
title: Rebuild in the background and drop outdated jobs
status: active
version: 0.2.0
rev: 0
page: REQ.HIST
slot: reqs
order: 2
requires: [R-HIST-001]
source: [F-HIST-1.AC6, F-HIST-5.AC2, F-HIST-2.AC7]
constrained_by: [A-EVAL-1, A-API-1, A-UI-1, ADR-2, ADR-6]
hash: 64f870b61691
pins: [specification@0.10.1]
---

C1: A-EVAL-1 MUST run every evaluation on a worker thread, never on the thread that calls the C interface.
C2: A-EVAL-1 MUST cancel a running job for a document when a newer one for that document is requested, and stop it before its next step or within 100 ms, whichever is later.
C3: A-EVAL-1 MUST discard the result of a cancelled or outdated job, except results already stored in the cache.
C4: A-API-1 MUST report the start, each finished step, the end and the cancellation of a job, each with the job number and the document revision it belongs to.
C5: A-EVAL-1 MUST publish a finished rebuild as one change, so that a shell never receives a mix of old and new parts of it.
C6: A-UI-1 MUST keep the last shown model visible and usable until the new one is published.
V1: A rapid series of edits ends with exactly one published result, for the last edit.
<!-- file: TC-1.md -->
---
id: TC-1
title: Fifty quick edits
verifies: [C1, C2, C3, C5]
---

GoogleTest.

**Given** a part of 20 steps where each step is padded to take 20 ms.

**When** the first dimension is changed 50 times at 10 ms intervals, from 10.1 to 15.0 mm.

**Then** each request returns in under 5 ms, only one rebuild is published, its first dimension is 15.0 mm, and all earlier jobs are reported as cancelled.
<!-- file: TC-2.md -->
---
id: TC-2
title: Events carry job and revision
verifies: [C4]
---

GoogleTest, C interface contract test.

**Given** a document at revision 7 with three steps.

**When** one edit is made.

**Then** the events are started, step 1 to step 3 finished, and ended, all with the same job number and revision 8.
<!-- file: TC-3.md -->
---
id: TC-3
title: The old model stays until the new one is ready
verifies: [C6]
---

Qt Test.

**Given** the part of TC-1 is shown.

**When** one edit is made and the viewport is inspected 50 ms later.

**Then** the old model is still drawn and can be orbited; after the job ends the new one is drawn without an empty frame in between.
<!-- file: prose.md -->
**Requirement.** Rebuilding never runs on the thread that calls the core, so the window stays responsive. When a newer edit arrives, the running job for that document is stopped: before its next step, or within 100 ms if a step is in progress and the kernel allows it (assumed); a long kernel call finishes first, and its result is thrown away. Steps that were already finished stay in the cache. The shell is told when a job starts, when each step is done, and when the job ends or is cancelled, always with the job number and the document revision. A rebuild is published as a whole: the shell shows the old model until the complete new one is ready.

**Rationale.** Dragging produces many edits a second. Only the last one matters, and showing half-finished results would look like a broken model (SRC-15#p42, SRC-15#p45).

**Verification.** A test sends 50 edits in quick succession and looks at the events and the published models.
