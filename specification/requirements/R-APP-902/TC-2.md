---
id: TC-2
title: Labels separate core and shell tests
verifies: [C1, C2]
---

**Given** the same build.
**When** `ctest --test-dir build -N -L core` and `ctest --test-dir build -N -L shell` list tests.
**Then** no test appears in both lists, every test has one of the labels `core`, `shell`, `acceptance` or `build`, and the programs behind the `core` list do not link Qt.
