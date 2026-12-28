---
id: TC-5
title: A name is no formula
verifies: [C8]
---

GoogleTest.

**Given** parts named `=1+1`, `+1`, `-1`, `@x` and one that starts with a space or a line break before such a character,
**when** the list is saved as CSV,
**then** each of these texts starts with an apostrophe and stands in one cell, and other names are unchanged.
