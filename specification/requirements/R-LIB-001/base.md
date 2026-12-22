---
id: R-LIB-001
title: Store library parts as data only
status: active
version: 0.2.0
rev: 0
page: REQ.LIB
slot: reqs
order: 1
source: [F-LIB-1.C2, F-LIB-1.C4, F-LIB-1.C6, F-LIB-3.C6, F-LIB-1.AC7]
constrained_by: [A-LIB-1, A-FILE-1, M-LIB-1, M-PART-1, A-BLD-1]
design: [UXR-LIB-001]
hash: 4b3be2223680
pins: [specification@0.12.7]
---

C1: A-LIB-1 MUST load a library part from one file that holds a parametric part, its open settings, a size table, connectors, a footprint and metadata, as listed in M-LIB-1.
C2: A-LIB-1 MUST refuse a file with an unknown step type, a missing required field, a size that names an unknown setting, or an ID already in use in that library, and name the fault.
C3: A-LIB-1 MUST NOT run, load or pass on any code, macro, script or link from a library file, and MUST refuse a file that contains an entry of an unknown kind.
C4: A-LIB-1 MUST refuse files over 20 MB, over 2,000 steps or over 10,000 size rows before it evaluates them.
C5: A-LIB-1 MUST supply the source of the dimensions for each part, and "Source not stated" when the field is empty.
C6: A-FILE-1 MUST store a copy of each library part that a project uses, with its version, inside the project file.
C7: A-BLD-1 MUST build every size of every built-in part in CI and fail when one does not build or has no source.
V1: The shipped library and a set of faulty files are loaded.
<!-- file: TC-1.md -->
---
id: TC-1
title: A sound part
verifies: [C1, C5]
---

GoogleTest.

**Given** a library file for an M3 socket head screw with sizes M3 × 8 and M3 × 10 and source ISO 4762, and a copy without a source.

**When** both are loaded and the second size is evaluated.

**Then** the screw is 10 mm long under the head; the sources read "ISO 4762" and "Source not stated".
<!-- file: TC-2.md -->
---
id: TC-2
title: Faulty and hostile files
verifies: [C2, C3, C4]
---

GoogleTest.

**Given** files with an unknown step type, without an ID, with a size for a setting that does not exist, with an embedded script, with a link to a web address, and one of 25 MB.

**When** each is loaded with network access watched.

**Then** each is refused with its own reason, no process is started, and no connection is opened.
<!-- file: TC-3.md -->
---
id: TC-3
title: The project keeps a copy
verifies: [C6]
---

GoogleTest.

**Given** a project with the screw; the library part is then changed to a new version and the library folder removed.

**When** the project is opened.

**Then** the screw has its old shape and version, and no error is reported.
<!-- file: TC-4.md -->
---
id: TC-4
title: The shipped library
verifies: [C7]
---

GoogleTest in CI.

**Given** all built-in parts.

**When** every size is built.

**Then** every result is a valid solid and every part has a source.
<!-- file: prose.md -->
**Requirement.** A library part is a normal parametric part in a file, with five additions: which settings a user may change, a table of named sizes (M3 × 8), named connectors for snapping, the footprint it cuts into its neighbour, and information such as shelf, tags, owner, licence and the source of its dimensions. The file contains data only. Nothing in it is ever run, links are not followed, and anything HackCAD does not know makes it refuse the file with the reason. Files over 20 MB, 2,000 steps or 10,000 sizes are refused too (assumed limits). A part without a source says "Source not stated". A project keeps a copy of each library part it uses, with its version, so it opens without the library. In CI every size of every built-in part is built, and a part without a source fails the build.

**Rationale.** One mechanism for built-in parts, gears and members' own parts keeps the library simple (SRC-15#p48, SRC-15#p50). Files from a shared folder must be safe to open (SRC-15#p58).

**Verification.** The shipped parts and faulty files.
