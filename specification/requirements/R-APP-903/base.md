---
id: R-APP-903
title: Libraries are evaluated, recorded and licence-checked
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 903
source: [ADR-5, SRC-17#p9, SRC-15#p58]
constrained_by: [A-BLD-1]
requires: [R-APP-901]
hash: 8a0788625f14
---

C1: A-BLD-1 MUST keep one entry per manifest library in `docs/dependencies.md` with purpose, stability, its own dependencies, share used, licence and version
C2: A-BLD-1 MUST have entries for `qtbase`, `opencascade`, `eigen3` and `gtest` as soon as the manifest exists
C3: A-BLD-1 MUST provide a ctest check, `dependency_record`, that fails and names the library when a manifest library has no entry or an entry has an empty field
C4: A-BLD-1 MUST fail the check for any library whose licence is GPL or AGPL, or is not on the allowed list
C5: A-BLD-1 MUST fail the check when a library recorded as LGPL is built as a static library in a desktop preset
V1: Adding a library to `vcpkg.json` without an entry, or with a GPL licence, makes `ctest` fail with its name
<!-- file: TC-1.md -->
---
id: TC-1
title: The repository's own record is complete
verifies: [C1, C2, C3]
---

**Given** the repository with its manifest and `docs/dependencies.md`.
**When** `ctest --test-dir build -R dependency_record` runs.
**Then** it passes and prints one line per library, including `qtbase`, `opencascade`, `eigen3` and `gtest`, each with a licence and a version.
<!-- file: TC-2.md -->
---
id: TC-2
title: An unrecorded library is named
verifies: [C3]
---

**Given** a fixture manifest that adds `fmt`, with no entry for it, and a second fixture whose `eigen3` entry has no licence.
**When** the check runs on each.
**Then** the first fails with a line containing `fmt` and `no entry`; the second fails with `eigen3` and `licence`.
<!-- file: TC-3.md -->
---
id: TC-3
title: GPL and static LGPL are refused
verifies: [C4, C5]
---

**Given** three fixtures: a library recorded as `GPL-3.0`, one recorded as `Proprietary`, and `opencascade` recorded as LGPL with the static triplet `arm64-osx`.
**When** the check runs on each.
**Then** all three fail: the first names the GPL licence, the second says the licence is not on the allowed list, the third says the library must be shared.
<!-- file: prose.md -->
**Requirement.** No library enters the build without a written evaluation. A file in the code repository, `docs/dependencies.md`, has one entry per library: what it is for and how hard that is to write ourselves, how stable and well kept it is, what it pulls in, how much of it we use, its licence, and the pinned version. The first entries are Qt 6, Open CASCADE, Eigen and GoogleTest. A check compares the file with the vcpkg manifest and fails when a library is missing or its licence is not allowed. Allowed licences are MIT, BSD, Boost, Apache-2.0, zlib and MPL-2.0; LGPL is allowed when the library is shared. GPL is never allowed.

**Rationale.** One developer must be able to update, audit and rebuild everything (SRC-17#p2), and one GPL library would close the App Store to the later iPad apps (SRC-17#p9). The file name and the exact list of licences are assumed from the licences the sources accept.

**Verification.** The check passes on the repository, and fails on copies of it with an unrecorded library, a GPL library, and an LGPL library built statically.
