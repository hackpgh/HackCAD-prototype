---
id: R-APP-005
title: Saving is stable, complete and safe
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 5
source: [F-APP-1.AC4, F-APP-1.C5, SRC-15#p48]
constrained_by: [A-FILE-1]
design: [UC-SHELL-10.X1]
requires: [R-APP-004]
hash: 8caf00f2be4b
---

C1: A-FILE-1 MUST write JSON with a fixed key order, one array entry per feature, UTF-8 and line feeds, so that the same document always gives byte-identical `document.json`.
C2: A-FILE-1 MUST write numbers so that reading them back gives the identical value, with a point as the decimal sign in every system language.
C3: A-FILE-1 MUST keep every field and archive entry it does not recognise, and write it back unchanged in its place.
C4: A-FILE-1 MUST write to a temporary file in the same folder and replace the project file only when the temporary file is complete.
C5: A-FILE-1 MUST leave the existing project file unchanged when saving fails, and report the reason (disk full, locked, no permission).
V1: Changing one feature changes only that feature's entry.
<!-- file: TC-1.md -->
---
id: TC-1
title: Small changes make small differences
verifies: [C1]
---

GoogleTest, core.

**Given** a project with 10 features, saved twice without a change, then saved after feature 5's distance goes from 10 to 12.
**When** the three `document.json` texts are compared.
**Then** the first two are identical, and the third differs only in lines inside feature 5's entry.
<!-- file: TC-2.md -->
---
id: TC-2
title: Numbers survive, in any language
verifies: [C2]
---

GoogleTest, core.

**Given** parameters with the values 0.1, 1/3, 25.4 × 23/32 and 1e-9, with the process locale set to de_DE.
**When** the document is saved and reopened.
**Then** each value is bit-identical, and the file contains `0.1` and no `0,1`.
<!-- file: TC-3.md -->
---
id: TC-3
title: Unknown data is kept
verifies: [C3]
---

GoogleTest, core.

**Given** a saved project to which `"futureFlag": true` is added in feature 2, `"futureList": [1,2]` at the top level, and an archive entry `future/data.bin` of 64 bytes.
**When** it is opened, feature 1 is changed, and it is saved.
**Then** both fields are present at the same places with the same values, and `future/data.bin` is byte-identical.
<!-- file: TC-4.md -->
---
id: TC-4
title: A failed save harms nothing
verifies: [C4, C5]
---

GoogleTest, core, with a file layer that can be told to fail.

**Given** an existing project file and a changed document.
**When** saving fails after half the bytes with "disk full", then with "no permission", and then the process is killed during the write.
**Then** each time the project file's checksum is unchanged, the first two errors name the reason, and after the failures no temporary file is left in the folder.
<!-- file: prose.md -->
**Requirement.** The same document always produces byte-identical JSON: fixed key order, one entry per feature, UTF-8, and line feeds. Numbers are written so that they read back as exactly the same value, always with a decimal point, whatever the system language. Fields and archive entries that this version does not know are kept and written back in place. Saving writes a temporary file beside the project and swaps it in only when complete. If saving fails because the disk is full, the file is locked or permission is missing, the existing file stays as it was and the reason is reported.

**Rationale.** Projects live well in version control only if a small change makes a small difference (SRC-15#p48). Keeping unknown data protects files shared between members on different versions.

**Verification.** GoogleTest compares bytes, injects unknown fields and simulates failures.
