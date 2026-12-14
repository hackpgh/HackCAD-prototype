---
id: TC-3
title: Files that fail
verifies: [C5, C6, C7]
---

GoogleTest, core.

**Given** a text file renamed `.step`; a file cut off half-way; a file in which one face of a cube has an unsupported surface; a 200 MB file; and a cube with a gap of 0.005 mm between two faces, and one with a missing face.
**When** each is imported, and the large one is cancelled after 1 s.
**Then** the first two give a reason and no change; the third reports "1 of 6 faces"; the cancel takes at most 2 s and changes nothing; the gap is repaired to a solid; and the last is marked as a surface body.
