---
id: TC-1
title: Three origins
verifies: [C1, C2, C7]
---

GoogleTest.

**Given** a temporary space folder with three parts, one of them faulty, and an own library with one.

**When** the libraries are read and a write to a built-in part is tried.

**Then** the two sound space parts, the own one and all built-in ones are listed with their origin; the fault is in the log; the write is refused.
