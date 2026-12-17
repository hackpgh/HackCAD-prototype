---
id: A-BLD-1.CR-1
target: A-BLD-1
kind: clarification
version: 0.10.28
date: 2026-12-17
issue: "#221"
summary: "as built (#221): audit of the clean-ups #179-#189, #177, #191, #217 and the known gaps #218-#220"
from: 9e84440aae95
to: 5e6446e2ca47
---

## Clauses

@ P6 insert after P5
+ provides: portability checks run by `ctest` on every machine that has the tools — `lint` (clang-tidy over `src/`: a variable read after a move, a standard name used without its header), `build.portable_names` (names that POSIX or Windows define), `build.warnings` (a small file for each kind of warning that must fail) and a compile of every header alone; the Mac build also includes the system headers Linux brings in by itself, so that a mistake found only on Linux or Windows fails there too

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,4 @@
 The commands from the project template, `cmake -S . -B build && cmake --build build` and `ctest --test-dir build`, stay valid. Coverage and documentation comments are measured and reported but do not fail a build; that was decided in the plan. Releases 0.1 to 0.3 are unsigned CI builds, and signed installers come with 1.0.
+
+
+**As built.** The checks of P6 exist because three of the four systems of CI found mistakes that the Mac let pass (#179, #185). The lint is skipped where clang-tidy is not found (CMake looks on the PATH and then in Homebrew's llvm); GitHub's Linux job installs it and must run it. The checks are described on the implementation pages for the build and for CI.
```
