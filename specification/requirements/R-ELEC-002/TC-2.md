---
id: TC-2
title: Same bytes, and nothing to export
verifies: [C5, C6]
---

GoogleTest.
Given the same circuit saved, reopened and exported again, then both files are byte-identical.
Given a project with an empty netlist, when it is exported, then the result is `nothing_to_export` and no file exists at the target path.
