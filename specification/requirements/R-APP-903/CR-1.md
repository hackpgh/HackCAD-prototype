---
id: R-APP-903.CR-1
target: R-APP-903
kind: revision
version: 0.3.1
date: 2026-12-14
issue: 1
summary: "as built (#1): the allowed licences are a clause, and a static LGPL library found by the build is refused too"
from: 8a0788625f14
to: 74261ed5fc84
---

## Clauses

@ C5 edit
~ A-BLD-1 MUST fail the check when a library recorded as LGPL is built as a static library in a desktop preset{+ or was found as a static library by the build that runs the check+}
@ C6 insert after C5
+ A-BLD-1 MUST allow only the licences MIT, BSD-2-Clause, BSD-3-Clause, BSL-1.0, Apache-2.0, Zlib and MPL-2.0, and LGPL under C5

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -3,7 +3,7 @@
 title: GPL and static LGPL are refused
-verifies: [C4, C5]
+verifies: [C4, C5, C6]
 ---
 
-**Given** three fixtures: a library recorded as `GPL-3.0`, one recorded as `Proprietary`, and `opencascade` recorded as LGPL with the static triplet `arm64-osx`.
+**Given** three fixtures: a library recorded as `GPL-3.0`, one recorded as `Proprietary`, and `opencascade` recorded as LGPL with the static triplet `arm64-osx`; and `opencascade` found as a static library by the build.
 **When** the check runs on each.
-**Then** all three fail: the first names the GPL licence, the second says the licence is not on the allowed list, the third says the library must be shared.
+**Then** all fail: the first names the GPL licence, the second says the licence is not on the allowed list, the last two say the library must be shared.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** No library enters the build without a written evaluation. A file in the code repository, `docs/dependencies.md`, has one entry per library: what it is for and how hard that is to write ourselves, how stable and well kept it is, what it pulls in, how much of it we use, its licence, and the pinned version. The first entries are Qt 6, Open CASCADE, Eigen and GoogleTest. A check compares the file with the vcpkg manifest and fails when a library is missing or its licence is not allowed. Allowed licences are MIT, BSD, Boost, Apache-2.0, zlib and MPL-2.0; LGPL is allowed when the library is shared. GPL is never allowed.
+**Requirement.** No library enters the build without a written evaluation. A file in the code repository, `docs/dependencies.md`, has one entry per library: what it is for and how hard that is to write ourselves, how stable and well kept it is, what it pulls in, how much of it we use, its licence, and the pinned version. The first entries are Qt 6, Open CASCADE, Eigen and GoogleTest. A check compares the file with the vcpkg manifest and fails when a library is missing or its licence is not allowed. Allowed licences are MIT, BSD, Boost, Apache-2.0, zlib and MPL-2.0; LGPL is allowed when the library is shared. GPL is never allowed. The check reads the licence as the identifier in backticks at the start of the field. It covers the libraries named in the manifest; what those pull in is written by hand in the entry.
 
```
