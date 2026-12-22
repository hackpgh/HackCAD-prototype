---
id: TC-5
title: One refused file does not stop the others
verifies: [C8]
---

GoogleTest (`tests/core/library/api_test.cpp`, `part_test.cpp`).

**Given** a space folder with one sound part and files that are faulty, 25 MB, hold a duplicate ID, or hold a script or a link.

**When** the library is loaded.

**Then** the sound part and the built-in parts are in it, and each refused file is listed with its reason (`reads_the_space_and_names_refused_files`, `the_space_and_the_member_add_parts`, `faulty_files_are_refused_with_their_reasons`).
