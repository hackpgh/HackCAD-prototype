---
id: R-APP-904
title: Every push builds and tests on three systems
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 904
source: [A-BLD-1.K5, SRC-17#p7, SRC-17#p8, SRC-29#p7]
constrained_by: [A-BLD-1]
requires: [R-APP-901, R-APP-902]
hash: 4e5e92465a7f
---

C1: A-BLD-1 MUST run the workflow on every push and every pull request, with one job each for macOS arm64, Linux x64 and Windows x64
C2: A-BLD-1 MUST configure, build and test in each job with the preset of its system, and fail the job when any of these steps fails
C3: A-BLD-1 MUST compile HackCAD's own code with Clang, `-Wall -Wextra -Wpedantic` (or their clang-cl form) and warnings as errors, with library headers treated as system headers
C4: A-BLD-1 MUST let the other jobs finish when one job fails
C5: A-BLD-1 MUST restore built libraries from a cache whose key contains the preset, the baseline and a hash of `vcpkg.json`
C6: A-BLD-1 MUST upload the ctest log and JUnit results of each job for 14 days, also when tests fail
V1: A push shows three jobs; breaking a test on Windows only turns exactly that job red while the others finish
<!-- file: TC-1.md -->
---
id: TC-1
title: A push starts three jobs
verifies: [C1, C2]
---

**Given** a branch with a change to one core file.
**When** it is pushed.
**Then** one workflow run starts with three jobs, for `mac-arm64`, `linux-x64` and `win-x64`; each log shows the configure, build and test commands with that preset, and the run is green.
<!-- file: TC-2.md -->
---
id: TC-2
title: One failing system does not stop the rest
verifies: [C2, C4, C6]
---

**Given** a trial branch with a GoogleTest case that fails only when `_WIN32` is defined.
**When** it is pushed.
**Then** the Windows job fails, the macOS and Linux jobs finish green, and the Windows job still offers a JUnit file that names the failed case.
<!-- file: TC-3.md -->
---
id: TC-3
title: Our warnings fail, library warnings do not
verifies: [C3]
---

**Given** a trial branch that adds an unused variable to a core source file, and another that includes a library header known to give a warning.
**When** both are built in CI.
**Then** the first fails on all three systems with `-Wunused-variable`; the second passes.
<!-- file: TC-4.md -->
---
id: TC-4
title: Libraries come from the cache
verifies: [C5]
---

**Given** a green run, followed by a push that changes only a test.
**When** the second run configures.
**Then** its log shows the cache restored and no library compiled; after a change to the baseline, the key differs and the libraries are built again.
<!-- file: prose.md -->
**Requirement.** A GitHub Actions workflow builds HackCAD and runs its tests on macOS, Linux and Windows for every push to any branch and for every pull request. Each system uses its preset. Compiler warnings from Clang count as errors in our own code but not in libraries. Built libraries are cached by manifest and system, so a run that changes no library does not rebuild them. One system failing does not stop the others. Test results and logs can be downloaded from the run.

**Rationale.** Development happens on macOS and Linux while most makerspace machines run Windows, so Windows problems must be found by CI, not in the shop (SRC-17#p7-8). Building on each system avoids cross-compiling. Hosted runners are free for a public repository.

**Verification.** The workflow file is checked, and trial pushes show the three jobs, a failing test on one system, a warning that stops the build, and a cache hit.
