---
id: TC-2
title: Drive gone
verifies: [C4, C5]
---

Qt Test.

**Given** a space folder that was read once and now does not answer.

**When** HackCAD is started and a project that uses two space parts is opened.

**Then** the window is usable at once; after 5 s the grey offline line appears; the shelf shows the last list; the project is complete.
