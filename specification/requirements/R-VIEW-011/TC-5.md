---
id: TC-5
title: Asking changes nothing
verifies: [C8, C10]
---

GoogleTest, core, through the C interface.

**Given** a saved project with a filleted box.
**When** 100 measurements are asked, then the fillet is deleted and its former edge is measured.
**Then** after the 100 the command log has the same length and the document is still unmodified; the last query returns an error naming the missing edge, with no value.
