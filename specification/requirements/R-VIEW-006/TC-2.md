---
id: TC-2
title: Only a view
verifies: [C5, C6, C7]
---

Qt Test, shell.

**Given** the box with a section, and a second body completely on the hidden side.
**When** the hidden body's place is clicked, an STL is exported, the panel is closed with "Done", the chip is clicked, and "Close section" is clicked.
**Then** nothing is selected; the STL equals one exported without a section; the document text and undo list are unchanged; the chip showed "Section on"; and at the end both bodies are whole.
