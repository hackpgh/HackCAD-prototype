---
id: R-APP-910.CR-1
target: R-APP-910
kind: correction
version: 0.20.18
date: 2026-12-22
issue: "#320"
summary: "as built (#320 audit): new definition criteria covered by clauses and test cases (F-APP-4 AC7 AC8, F-APP-5 AC8, F-LIB-1 AC8, F-XCH-4 AC3 AC6 AC7, F-ELEC-3 AC14 AC15, F-FEAT-12 AC6 AC7, F-DRW-1 AC7); A-API-1 lists the printer, library, cutting and circuit functions"
from: 66d4105d8c48
to: 93dbfceb5718
---

## Clauses

@ meta.source
- [A-BLD-1.P5, ADR-5.C2, SRC-29#p2, SRC-29#p8]
+ [A-BLD-1.P5, ADR-5.C2, SRC-29#p2, SRC-29#p8, F-APP-5.AC8]
@ C2 edit
~ A-BLD-1 MUST attach `HackCAD-<version>-macos-arm64.zip`, `-linux-x64.tar.gz` and `-windows-x64.zip` with a [-SHA-256-]{+`SHA256SUMS`+} [-list-]{+file+} to a GitHub release marked as pre-release for versions below 1.0.0
@ C3 edit
~ A-BLD-1 MUST make packages that start {+when unpacked on their own in another folder, +}on a clean [-machine-]{+machine,+} without extra downloads
@ C10 insert after C9
+ A-BLD-1 MUST make a package from a build with one command, `python3 tools/package.py make <build folder>`, and the release workflow MUST run exactly the commands of that tool: `version`, `make`, `check` and `sums`.

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -3,3 +3,3 @@
 title: Packages are complete
-verifies: [C3, C4, C5, C6, C8]
+verifies: [C3, C4, C5, C6, C8, C10]
 ---
@@ -9 +9,3 @@
 **Then** each prints `0.0.1`; each has `INSTALL.txt`, separate Qt and Open CASCADE library files, and one licence file per manifest library; and `codesign --verify --deep` accepts the macOS app.
+
+Run by `tests/buildsystem/test_package.py`, which makes the package of the build with `tools/package.py make`, unpacks it into another folder with `tools/package.py check`, and starts the app there; the release workflow calls the same four commands.
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Verification.** A trial tag produces the pre-release, the packages start on clean machines, and a tester follows each note by hand.
+
+**One command.** `tools/package.py` is the whole of packaging (`version`, `make`, `check`, `sums`); the workflow only calls it, so a package can be made and checked on any computer the same way (C10). `SHA256SUMS` is written as `sha256sum` writes it, so `sha256sum -c` checks the archives.
```
