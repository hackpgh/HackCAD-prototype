---
id: R-APP-006
title: Old and newer files open
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 6
source: [F-APP-1.AC3, F-APP-1.C5, SRC-15#p48]
constrained_by: [A-FILE-1]
design: [SCR-SHELL-01.S6, UC-SHELL-10.X2, UC-SHELL-10.X3]
requires: [R-APP-005]
hash: 3957e263e414
---

C1: A-FILE-1 MUST upgrade an older file in memory by applying the pure functions `migrate_vN_to_vN+1` in order, from its format version to the current one.
C2: A-FILE-1 MUST provide and test one such function for every increase of the format version.
C3: A-FILE-1 MUST keep a copy of the original as `‹name›.v<N>.hackcad` beside the project before the first save in a newer format, and not overwrite an existing copy.
C4: A-FILE-1 MUST report that a file has a newer format version, with the app version that wrote it, and open it only after the member confirms.
C5: A-FILE-1 MUST keep the higher format version number when it saves a file written by a newer version.
V1: One stored sample of every released format opens and rebuilds.
<!-- file: TC-1.md -->
---
id: TC-1
title: Every released format still opens
verifies: [C1, C2]
---

GoogleTest, core; the samples live in the test folder, one per format version.

**Given** the sample files for format versions 0 up to the current one, each with its expected volumes in a side file.
**When** each is opened.
**Then** all open without an error with volumes within 0.001 % of the expected, and the number of migration functions equals the current format version.
<!-- file: TC-2.md -->
---
id: TC-2
title: The original is kept once
verifies: [C3]
---

GoogleTest, core.

**Given** `bracket.hackcad` in format N−1.
**When** it is opened, changed and saved twice.
**Then** one copy exists, named with its old version number and byte-identical to the original, and the second save does not change it.
<!-- file: TC-3.md -->
---
id: TC-3
title: A newer file asks first and keeps its version
verifies: [C4, C5]
---

GoogleTest, core.

**Given** a file with the format version current + 1, app version "9.9" and an unknown field.
**When** it is opened without confirmation, then with it, and saved.
**Then** the first call returns "newer format" with "9.9" and no document; the second opens it; the saved file still has the version current + 1 and the unknown field.
<!-- file: prose.md -->
**Requirement.** Each change of the file format comes with one small, tested function that turns version N into version N + 1. An older file is upgraded in memory by running these in order. Before the first save in the new format, the original is kept beside the project as, for example, `bracket.v3.hackcad`; an existing copy is never overwritten. A file from a newer HackCAD is reported as such, with the version that wrote it, and opens only after the member agrees. What this version does not understand is kept (R-APP-005), and the file keeps its higher format number when saved.

Keeping a copy and asking for confirmation are assumed; the sources require migrations and the preservation of unknown fields.

**Rationale.** Members' files outlive app versions, and lab computers are not all updated on the same day.

**Verification.** GoogleTest with a stored sample file for every released format.
