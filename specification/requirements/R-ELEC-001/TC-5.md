---
id: TC-5
title: Older and broken project files
verifies: [C10, C11]
---

GoogleTest (`tests/core/netlist_test.cpp`).

**Given** a project saved before the netlist existed, one with unknown fields from a newer HackCAD, and files whose netlist or layouts break a limit or name another netlist.

**When** each is opened and saved again.

**Then** the first opens and saves without the two keys, the second keeps its unknown fields, and each broken one is refused whole with the fault named (`kept_in_the_document_and_absent_from_older_ones`, `broken_netlists_in_files_are_refused`).
