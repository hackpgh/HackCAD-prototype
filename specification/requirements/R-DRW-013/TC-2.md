---
id: TC-2
title: The part changes, and the PDF
verifies: [C2, C5]
---

Framework: GoogleTest and Qt Test.

**Given** a note with an arrow to an edge, one to an edge of a pocket, and one on the paper.

**When** the part is made longer, the pocket is deleted, and the sheet is exported.

**Then** the first arrow ends on its edge; the second is amber and has the choices of a dimension that lost its edge; the PDF holds the other two as searchable text, and the export dialog counts one left out.
