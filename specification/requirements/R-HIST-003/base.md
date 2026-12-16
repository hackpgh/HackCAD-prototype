---
id: R-HIST-003
title: Contain failures and keep the last good model
status: active
version: 0.2.0
rev: 0
page: REQ.HIST
slot: reqs
order: 3
requires: [R-HIST-001]
source: [F-HIST-2.AC4, F-HIST-2.AC7, F-HIST-1.AC5]
constrained_by: [A-EVAL-1, A-KERN-1, M-FEAT-1, M-PART-1, A-UI-1]
design: [SCR-MODEL-01.E5, SCR-MODEL-01.S3, SCR-MODEL-02.S3, SCR-MODEL-02.S4]
hash: 887ddf5faa60
pins: [specification@0.10.1]
---

C1: A-EVAL-1 MUST give every step one state: built, check, failed, not built or suppressed.
C2: A-KERN-1 MUST turn every kernel exception and every result that is empty or not a valid closed solid into an error value with a code, the measured values and the references involved.
C3: A-KERN-1 MUST retry a failed boolean, fillet or shell with a tolerance of 1e-5 mm and then 1e-4 mm before it reports an error.
C4: A-EVAL-1 MUST set a step with an error to failed and every later step of the same part that is not suppressed to not built, without evaluating them.
C5: A-EVAL-1 MUST evaluate parts that do not use the failed part as usual, and keep the last good input for parts that do, marking them as not up to date.
C6: A-EVAL-1 MUST keep the last shape of the part that was built to the end, and supply it for display while any step is failed.
C7: A-EVAL-1 MUST report a part with a failed step as not up to date, naming the first failed step, to every reader of its shape.
C8: A-EVAL-1 MUST NOT change, remove or reorder anything in the document because of a failure.
C9: A-UI-1 MUST show the banner "Showing the last good model" while the part on screen is not up to date.
V1: A fault-injection test makes each step of a ten-step part fail in turn.
<!-- file: TC-1.md -->
---
id: TC-1
title: Each step fails in turn
verifies: [C1, C2, C4, C6, C8]
---

GoogleTest with a kernel adapter that returns an error on request.

**Given** a part with ten steps, built to the end with volume V0.

**When** step k is made to fail after an edit of step 1, for k = 2 to 10.

**Then** step k is failed, steps k + 1 to 10 are not built, steps 1 to k − 1 are built or check, the shape for display still has volume V0, and the document is byte for byte the one after the edit.
<!-- file: TC-2.md -->
---
id: TC-2
title: Tolerance retries
verifies: [C3]
---

GoogleTest.

**Given** a kernel adapter that fails a boolean at the standard tolerance and at 1e-5 mm and succeeds at 1e-4 mm.

**When** a join step is evaluated.

**Then** three attempts are made, the step is built, and the log names the tolerance used.
<!-- file: TC-3.md -->
---
id: TC-3
title: Other parts and readers
verifies: [C5, C7]
---

GoogleTest.

**Given** parts A, B and C; C contains a socket made from A; a step of A fails.

**When** the document is evaluated after edits to A and B.

**Then** B is built with its new value. C keeps its last good shape and is marked not up to date. Asking for the shape of A for export returns the flag and the name of the failed step.
<!-- file: TC-4.md -->
---
id: TC-4
title: Banner
verifies: [C9]
---

Qt Test.

**Given** a box with a 3 mm wall and Fillet 2 of 1 mm.

**When** the radius is set to 50 mm and then back to 1 mm.

**Then** the banner "Showing the last good model · Fillet 2 needs attention" appears after the first change, the model is still drawn, and the banner disappears after the second.
<!-- file: prose.md -->
**Requirement.** Each step is in one of five states: built; check (built, but a face or edge was matched by likeness); failed; not built, because an earlier step failed; or suppressed. Any exception from the kernel, and any result that is empty or not a valid closed solid, becomes an error with a code, the measured values and the faces or edges involved. Before giving up, booleans, fillets and shells are tried again with a tolerance of 1e-5 mm and then 1e-4 mm (assumed). A failed step stops its own part only: later steps of that part are marked not built and are not attempted, and other parts carry on. A part that uses the failed part keeps its last good input and is marked as not up to date. The screen keeps the last model that was built to the end, with the banner "Showing the last good model". Everything that reads the part, such as an exporter, is told that it is not up to date and which step failed. A failure never changes the document.

**Rationale.** The sources ask for kernel errors to be caught per step and for the model to stay usable (SRC-15#p57, SRC-15#p61, SRC-16#p14). The "not up to date" flag matters because an old shape on screen must not be exported or milled as if it were the current one. A crash inside the kernel that cannot be caught is handled by replaying the command log after a restart (F-APP-2).

**Verification.** Faults are injected at each step; states, display shape and document are checked.
