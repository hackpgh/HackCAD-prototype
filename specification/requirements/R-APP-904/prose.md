**Requirement.** A GitHub Actions workflow builds HackCAD and runs its tests on macOS, Linux and Windows for every push to any branch and for every pull request. Each system uses its preset. Compiler warnings from Clang count as errors in our own code but not in libraries. Built libraries are cached by manifest and system, so a run that changes no library does not rebuild them. One system failing does not stop the others. Test results and logs can be downloaded from the run.

**Rationale.** Development happens on macOS and Linux while most makerspace machines run Windows, so Windows problems must be found by CI, not in the shop (SRC-17#p7-8). Building on each system avoids cross-compiling. Hosted runners are free for a public repository.

**Verification.** The workflow file is checked, and trial pushes show the three jobs, a failing test on one system, a warning that stops the build, and a cache hit.
