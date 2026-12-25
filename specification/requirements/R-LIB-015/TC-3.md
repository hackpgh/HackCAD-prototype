---
id: TC-3
title: Unlinked mirror
verifies: [C5]
---

Framework: GoogleTest.

**Given** a NEMA 17 motor inserted as a footprint in a plate and mirrored, with Keep linked on.

**When** Keep linked is switched off; the original is moved; the project is saved and opened again; the copy is deleted; then all is undone.

**Then** after the switch the plate has both sets of holes and the parts list says 2; moving the original moves only its own holes; the same is true after opening; deleting the copy removes its holes and the list says 1; each undo gives the state before.
