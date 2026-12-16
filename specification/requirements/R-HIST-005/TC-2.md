---
id: TC-2
title: Divided edge and divided face
verifies: [C4]
---

GoogleTest `resolver.takes_all_pieces_of_a_divided_edge_and_face`.

**Given** the plate with a fillet on the top back edge and a sketch on its top face.

**When** an earlier step cuts a 10 mm slot across the top from front to back.

**Then** both references are found: the fillet rounds both pieces of the edge, and the sketch stays on the top plane.
