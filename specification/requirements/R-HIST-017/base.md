---
id: R-HIST-017
title: Rebuild on release when a part is heavy
status: active
version: 0.2.0
rev: 0
page: REQ.HIST
slot: reqs
order: 17
requires: [R-HIST-016]
source: [F-HIST-5.AC4]
constrained_by: [A-UI-1, A-EVAL-1, A-HELP-1]
design: [SCR-MODEL-04.S4, SCR-MODEL-04.I3]
hash: a8664cf64ade
pins: [specification@0.19.8]
---

C1: A-UI-1 MUST measure the time from the request to the published result for every rebuild caused by the open sketch.
C2: A-UI-1 MUST switch the open sketch to rebuild on release when one rebuild takes longer than 1,000 ms, and show "Large part: it rebuilds when you let go" in the hint bar.
C3: A-UI-1 MUST NOT request a rebuild during a drag while on release applies, and MUST still rebuild at the end of a drag and on typed values.
C4: A-UI-1 MUST return to rebuilding on a pause when the sketch is opened again, or when two rebuilds in a row take less than 500 ms.
V1: A part with an artificial delay switches at the limit and back.
<!-- file: TC-1.md -->
---
id: TC-1
title: Over and back under the limit
verifies: [C1, C2, C3, C4]
---

Qt Test.

**Given** a sketch whose rebuild is delayed to 1,100 ms, then 1,200 ms, then 300 ms.

**When** a point is dragged with a pause and released; then it is dragged with a pause three more times.

**Then** the first pause starts a rebuild and the hint appears after it ends. The second drag has no rebuild during its pause, only one on release. After two rebuilds of 300 ms the hint is gone and the next pause starts a rebuild again.
<!-- file: prose.md -->
**Requirement.** HackCAD measures how long the finished part takes to follow the sketch. If one rebuild takes longer than 1 second, the solid is rebuilt only when the member lets go or types a value, and the hint bar says "Large part: it rebuilds when you let go". The sketch stays as smooth as before. HackCAD returns to rebuilding on a pause when two rebuilds in a row take less than half a second (assumed) or when the sketch is opened again.

**Rationale.** On large models a constant background rebuild helps nobody, and members should know why the picture waits (SRC-28#p8, SRC-29#p10).

**Verification.** A delay is added to one step in a test build; the toaster model is used for the performance check.
