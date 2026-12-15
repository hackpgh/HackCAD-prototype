---
id: TC-2
title: Faulty files and a missing folder
verifies: [C3, C4, C6]
---

GoogleTest, core.

**Given** `machining.json` with the units `"furlongs"`, `woodworking.json` cut off half-way, `x.json` with a `script` key, and, in a second run, a folder that does not answer.
**When** the profiles are loaded.
**Then** all built-in types are unchanged; three reports name the file, with `units` and `script` named for the first and last; and the second run returns the built-in types within 2.5 s. In the iPadOS simulator that time is printed and not judged.
