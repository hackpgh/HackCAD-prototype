---
id: TC-6
title: A face without a name
verifies: [C8]
---

Framework: GoogleTest.

**Given** a part with one box.

**When** a sketch is attached to a fifth side of the box, to a face given by its number, and to a face of a feature that does not exist.

**Then** each is refused with the message that this cannot carry a sketch, and the part still has one feature.
