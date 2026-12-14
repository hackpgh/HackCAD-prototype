---
id: R-APP-904.CR-1
target: R-APP-904
kind: revision
version: 0.3.2
date: 2026-12-14
issue: 2
summary: "as built (#2): presets choose Clang, actions pinned and recorded, read-only workflow; warnings tested by ctest instead of trial branches"
from: 4e5e92465a7f
to: 48986516553b
---

## Clauses

@ C7 insert after C6
+ A-BLD-1 MUST choose `clang++` in the preset `linux-x64` and `clang-cl` in the preset `win-x64`
@ C8 insert after C7
+ A-BLD-1 MUST name every GitHub action by a full commit hash, have an entry for it in `docs/dependencies.md`, and give the workflow read access only

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -8,2 +8,2 @@
 **When** it is pushed.
-**Then** one workflow run starts with three jobs, for `mac-arm64`, `linux-x64` and `win-x64`; each log shows the configure, build and test commands with that preset, and the run is green.
+**Then** one workflow run starts with a build job each for `mac-arm64`, `linux-x64` and `win-x64`, beside the jobs of R-APP-905; each log shows the configure, build and test commands with that preset, and the run is green.
--- a/TC-3.md
+++ b/TC-3.md
@@ -3,7 +3,7 @@
 title: Our warnings fail, library warnings do not
-verifies: [C3]
+verifies: [C3, C7]
 ---
 
-**Given** a trial branch that adds an unused variable to a core source file, and another that includes a library header known to give a warning.
-**When** both are built in CI.
-**Then** the first fails on all three systems with `-Wunused-variable`; the second passes.
+**Given** the test `build.warnings`, which compiles with HackCAD's warning options one source file that has an unused variable, and another that includes a library header with an unused variable in it.
+**When** ctest runs it in the three build jobs.
+**Then** on all three systems the first file does not compile and the message names `-Wunused-variable`; the second compiles.
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,9 @@
+---
+id: TC-5
+title: Actions are pinned and may only read
+verifies: [C8]
+---
+
+**Given** a workflow that uses an action by a tag, and one that uses an action without an entry in `docs/dependencies.md`.
+**When** the tests `build.dependency_check`, `dependency_record` and `build.workflow` run.
+**Then** both workflows are refused by name; the project's own workflow passes, and its only permission is `contents: read`.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,4 @@
-**Requirement.** A GitHub Actions workflow builds HackCAD and runs its tests on macOS, Linux and Windows for every push to any branch and for every pull request. Each system uses its preset. Compiler warnings from Clang count as errors in our own code but not in libraries. Built libraries are cached by manifest and system, so a run that changes no library does not rebuild them. One system failing does not stop the others. Test results and logs can be downloaded from the run.
+**Requirement.** A GitHub Actions workflow builds HackCAD and runs its tests on macOS, Linux and Windows for every push to any branch and for every pull request. Each system uses its preset, and the presets for Linux and Windows choose Clang; on macOS the system's compiler is Clang already. The libraries themselves are built by vcpkg with the usual compiler of the system, which fits. Compiler warnings from Clang count as errors in our own code but not in libraries. Built libraries are cached by manifest and system, so a run that changes no library does not rebuild them. One system failing does not stop the others. Test results and logs can be downloaded from the run.
+
+The cache key ends with the number of the run, because GitHub never changes a stored cache: a run that built a library stores a new cache, and the next run takes the newest one for its preset, baseline and manifest, or failing that for its preset and baseline. vcpkg then checks for each library whether the stored build still fits. This also keeps what was built before a run failed.
 
@@ -4,2 +6,2 @@
 
-**Verification.** The workflow file is checked, and trial pushes show the three jobs, a failing test on one system, a warning that stops the build, and a cache hit.
+**Verification.** Tests read the workflow file and try the warning options on every system; trial pushes show the three jobs, a failing test on one system and a cache hit.
```
