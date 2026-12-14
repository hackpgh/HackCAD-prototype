---
id: R-APP-004
title: The .hackcad file
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 4
source: [F-APP-1.C1, F-APP-1.C6, F-APP-1.AC1, F-APP-1.AC5, SRC-15#p48]
constrained_by: [A-FILE-1, M-DOC-1]
design: [UC-SHELL-10]
requires: [R-APP-001]
hash: 8a52517f98a3
---

C1: A-FILE-1 MUST write a project as one zip file with the extension `.hackcad`, holding `manifest.json`, `document.json`, `library/` and, when available, `thumb.png` and `cache/`.
C2: A-FILE-1 MUST put the format version, app version, units and thumbnail reference in `manifest.json`, and parameters, parts, features, sketches, assemblies and drawings in `document.json`.
C3: A-FILE-1 MUST store a copy of every library template the project uses in `library/`, and open the project from those copies alone.
C4: A-FILE-1 MUST open a file whose `cache/` is missing, damaged or out of date, and rebuild the shapes from `document.json`.
C5: A-FILE-1 MUST refuse a file that is not a zip, or lacks a readable `manifest.json` or `document.json`, with a message naming the file and the missing part, and MUST NOT change the file.
C6: A-FILE-1 MUST reject any archive entry whose path is absolute or leaves the archive, and stop reading when the unpacked JSON exceeds 1 GB.
V1: A saved and reopened project has the same document text and body volumes.
<!-- file: TC-1.md -->
---
id: TC-1
title: Save and reopen
verifies: [C1, C2, C4]
---

GoogleTest, core.

**Given** a project in mm with the parameter `wall = 2`, a 40 × 20 × 10 mm extrude and a 2 mm shell open at the top.
**When** it is saved, unzipped for inspection, reopened, then reopened again after `cache/` is deleted, and again after one byte of a cache file is changed.
**Then** the archive holds `manifest.json` with the format version, app version and `mm`, and `document.json` with the parameter and both features; all three reopened projects serialise to the saved text; and the body's volume is 3,392 mm³ (8,000 less a 36 × 16 × 8 mm hollow) within 0.001 %.
<!-- file: TC-2.md -->
---
id: TC-2
title: Library parts travel in the file
verifies: [C3]
---

GoogleTest, core.

**Given** a project using the template "M3 × 10 socket screw" from a temporary library folder.
**When** the project is saved, the library folder is deleted, and the project is reopened.
**Then** it opens without an error, the screw has the same volume, and `library/` holds one template.
<!-- file: TC-3.md -->
---
id: TC-3
title: Damaged and hostile files
verifies: [C5, C6]
---

GoogleTest, core.

**Given** a text file renamed `a.hackcad`; a zip without `document.json`; a zip with half of `manifest.json`; a zip with the entry `../../evil.txt`; and a zip whose `document.json` unpacks to 1.1 GB.
**When** each is opened.
**Then** each returns an error naming the file and the cause (the second names `document.json`), no file appears outside the temporary folder, memory use stays under 1.5 GB, and every input file's checksum is unchanged.
<!-- file: prose.md -->
**Requirement.** A project is one zip file ending in `.hackcad`. It contains `manifest.json` (format version, app version, units, thumbnail reference), `document.json` (parameters, parts, features, sketches, assemblies, drawings), a `library/` folder with a copy of every library template used, and optionally a thumbnail and a shape cache. The project opens from these alone, so neither the library nor a network is needed. The cache is only a shortcut: if it is missing, damaged or old, shapes are rebuilt. A file that is not a zip, or lacks a readable manifest or document, is refused with a message naming the file and the missing part, and is left untouched. Files are shared between members, so entries that try to write outside the archive are rejected, and reading stops at 1 GB of unpacked JSON (limit assumed).

**Rationale.** The file stores intent; shapes are a disposable cache (SRC-15#p46). Library copies keep old projects stable when the library changes.

**Verification.** GoogleTest round trips and damaged files.
