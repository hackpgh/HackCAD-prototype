---
id: TC-1
title: The repository's own record is complete
verifies: [C1, C2, C3]
---

**Given** the repository with its manifest and `docs/dependencies.md`.
**When** `ctest --test-dir build -R dependency_record` runs.
**Then** it passes and prints one line per library, including `qtbase`, `opencascade`, `eigen3` and `gtest`, each with a licence and a version.
