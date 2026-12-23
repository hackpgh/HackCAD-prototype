---
id: TC-3
title: Faces over slot 16
verifies: [C7]
---

GoogleTest, core.

**Given** a body "Toaster" in slot 2 with a raised block whose faces are in slot 20.
**When** it is exported for each slicer and read back.
**Then** no triangle is painted, the body is in slot 2, and the export has one note: "Toaster uses slot 20, but slicers know 16 slots: its faces in slots over 16 keep the body's slot."
