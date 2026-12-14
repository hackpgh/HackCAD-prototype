---
id: TC-1
title: Partial override and a new type
verifies: [C1, C2]
---

GoogleTest, core.

**Given** a space folder with `woodworking.json` holding only the ID and the shelves Hardware, Lumber, Sheet goods; and `jewelry.json` with the ID `jewelry`, based on `print3d`.
**When** the profiles are loaded.
**Then** woodworking has the new shelf order and otherwise equals the built-in one; there are five types; and `jewelry` has millimetres.
