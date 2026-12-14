---
id: TC-1
title: The title test is a GoogleTest case
verifies: [C1, C3]
---

**Given** a build made with the plain commands.
**When** `ctest --test-dir build -L core -R title` runs.
**Then** one GoogleTest case runs and passes, comparing `core::title()` with `HackCAD`; searching `tests/core` finds no `QtTest` include.
