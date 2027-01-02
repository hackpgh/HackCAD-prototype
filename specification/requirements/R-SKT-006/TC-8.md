---
id: TC-8
title: An earlier step moves the face
verifies: [C1, C3, C6]
---

Framework: GoogleTest, `attach_earlier`.

**Given** a block of 100 × 60 × 10 mm, extruded from a sketch whose sizes are rules, and a second sketch on its side at x = 100; the same with a cut between the two, and with the second sketch on a body of another part that lies on that side itself or is made from its projected edges.

**When** only the first sketch, or only the cut, gets another size, also while the timeline is rolled back to before the extrude; that is undone and redone; the size leaves no body and then leaves one again; and the project is saved and opened.

**Then** the second sketch lies each time on the middle of the face as it is now, with a width of 140 mm at (140, 30, 5), and what is kept about the face is what the body shows; without a body it has the status `face lost` and stays where the face was last; and it lies on the face again when the body is back.
