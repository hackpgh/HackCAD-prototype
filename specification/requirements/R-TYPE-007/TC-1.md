---
id: TC-1
title: Only two fields change
verifies: [C2]
---

GoogleTest, core.

**Given** a woodworking project in inches with three features.
**When** the type is changed to `print3d` and Motion is added; then Undo runs.
**Then** the document text differs from the original only in the type and tool-set fields and in the process `cut` that its bodies keep, and is identical after Undo.
