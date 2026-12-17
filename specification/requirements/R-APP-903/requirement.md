---
id: R-APP-903
title: Libraries are evaluated, recorded and licence-checked
status: active
version: 0.3.1
rev: 1
page: REQ.APP
slot: reqs
order: 903
source: [ADR-5, SRC-17#p9, SRC-15#p58]
constrained_by: [A-BLD-1]
requires: [R-APP-901]
hash: 74261ed5fc84
refs: [A-BLD-1]
pins: [specification@0.10.28]
---

C1: A-BLD-1 MUST keep one entry per manifest library in `docs/dependencies.md` with purpose, stability, its own dependencies, share used, licence and version
C2: A-BLD-1 MUST have entries for `qtbase`, `opencascade`, `eigen3` and `gtest` as soon as the manifest exists
C3: A-BLD-1 MUST provide a ctest check, `dependency_record`, that fails and names the library when a manifest library has no entry or an entry has an empty field
C4: A-BLD-1 MUST fail the check for any library whose licence is GPL or AGPL, or is not on the allowed list
C5: A-BLD-1 MUST fail the check when a library recorded as LGPL is built as a static library in a desktop preset or was found as a static library by the build that runs the check
C6: A-BLD-1 MUST allow only the licences MIT, BSD-2-Clause, BSD-3-Clause, BSL-1.0, Apache-2.0, Zlib and MPL-2.0, and LGPL under C5
V1: Adding a library to `vcpkg.json` without an entry, or with a GPL licence, makes `ctest` fail with its name
