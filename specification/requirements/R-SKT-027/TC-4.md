---
id: TC-4
title: Renumbered, divided, of another kind, and back
verifies: [C1, C6, C7]
---

Framework: GoogleTest. In `projection.edges_that_are_renumbered_divided_or_of_another_form` and `projection.keeps_what_lost_its_source`.

**Given** a projected edge of a box.

**When** the edges of the box get other numbers, the edge is divided in two, is whole again, and is then seen from its end.

**Then** the line follows the renumbered edge, is `source lost` in place while the edge is divided, follows again when it is whole, and is lost again when only a point of it is seen.
