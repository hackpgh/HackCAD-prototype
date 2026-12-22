---
id: R-APP-910
title: Early releases are unsigned builds with an install note
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 910
source: [A-BLD-1.P5, ADR-5.C2, SRC-29#p2, SRC-29#p8]
constrained_by: [A-BLD-1, A-UI-1]
requires: [R-APP-904]
hash: 66d4105d8c48
pins: [specification@0.12.7]
---

C1: A-BLD-1 MUST build release packages with the three desktop presets when a tag `v<major>.<minor>.<patch>` is pushed
C2: A-BLD-1 MUST attach `HackCAD-<version>-macos-arm64.zip`, `-linux-x64.tar.gz` and `-windows-x64.zip` with a SHA-256 list to a GitHub release marked as pre-release for versions below 1.0.0
C3: A-BLD-1 MUST make packages that start on a clean machine without extra downloads
C4: A-BLD-1 MUST put in each package the licence text of every library, with where to get its source, and an `INSTALL.txt` for its own operating system
C5: A-UI-1 MUST show the version of the tag in the app, with `--version` and in problem reports
C6: A-BLD-1 MUST give the macOS package an ad-hoc signature that `codesign --verify` accepts
C7: A-BLD-1 MUST publish nothing when a build or a test of the tagged commit fails
C8: A-BLD-1 MUST ship Qt, Open CASCADE and the other LGPL libraries as separate shared files in each package
C9: A-BLD-1 MUST ignore tags of any other form, such as `v0.1.0-rc`
V1: The tag `v0.1.0-rc` is ignored, `v0.1.0` gives one pre-release with three packages, and each starts on a machine that never had HackCAD
<!-- file: TC-1.md -->
---
id: TC-1
title: A tag makes a pre-release
verifies: [C1, C2, C7, C9]
---

**Given** a fork with a green main branch.
**When** the tag `v0.0.1` is pushed, then `v0.0.2` on a commit with a failing test, then `v0.0.3-rc`.
**Then** the first gives a pre-release with three archives and `SHA256SUMS`, whose hashes match; the second gives no release; the third starts no release run.
<!-- file: TC-2.md -->
---
id: TC-2
title: Packages are complete
verifies: [C3, C4, C5, C6, C8]
---

**Given** the three archives of `v0.0.1`.
**When** a Python check unpacks them and the app runs with `--version`.
**Then** each prints `0.0.1`; each has `INSTALL.txt`, separate Qt and Open CASCADE library files, and one licence file per manifest library; and `codesign --verify --deep` accepts the macOS app.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: A tester installs by the note
verifies: [C3, C4]
---

**Given** a Mac, a Windows 11 PC and a Linux PC in the shop that never had HackCAD, and a tester who has not seen the note.
**When** the tester downloads the package and follows only `INSTALL.txt`.
**Then** the start screen opens on each within five minutes, without administrator rights and without help.
<!-- file: prose.md -->
**Requirement.** Pushing a tag such as `v0.1.0` makes CI build, test and package HackCAD for macOS, Linux and Windows, and attach the three packages to a GitHub pre-release. A package is a folder in an archive that runs without installing anything else: it holds the app, its libraries as separate files, the built-in library and profiles, all licence texts, and `INSTALL.txt`. The note says how to start the app on that system although it is not signed: on macOS through System Settings ▸ Privacy & Security ▸ Open Anyway, on Windows through More info ▸ Run anyway, and on Linux by unpacking and running it. The same workflow serves 0.2 and 0.3. Signed installers come with 1.0.

**Rationale.** Testers at HackPGH should get a release after stage S5 without waiting for certificates (plan section 0). "Unsigned" means without a developer identity; Apple Silicon refuses to run code with no signature at all, so the macOS build carries a local, ad-hoc one. The licence texts and separate libraries meet the LGPL duties in ADR-5.

**Verification.** A trial tag produces the pre-release, the packages start on clean machines, and a tester follows each note by hand.
