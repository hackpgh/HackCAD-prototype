---
id: TC-1
title: The mill stand's folders
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** a project `mill-stand` with 12 cut bodies, 1 laser body from 1/8 in acrylic, 3 print bodies, a ref body, bought parts and a wiring list, with stand-ins for the exporters of cut and electronics,
**when** exported by process into an empty folder,
**then** `mill-stand` has exactly the folders cut, laser, print and electronics; print has one 3MF with 3 bodies and laser one DXF with 1 outline.
