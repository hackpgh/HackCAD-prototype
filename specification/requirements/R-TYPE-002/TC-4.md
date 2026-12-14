---
id: TC-4
title: What a new type is based on
verifies: [C7]
---

GoogleTest, core.

**Given** `print3d.json` that changes the name and the shelves of the built-in type, `jewelry.json` with the ID `jewelry`, based on `print3d`, and two files with new IDs, one without `basedOn` and one with a `basedOn` that is no built-in type.
**When** the profiles are loaded.
**Then** `jewelry` has the toolbar, shelves and units of the built-in `print3d`, and its ID as its name; the other two are ignored and reported with the key `basedOn`.
