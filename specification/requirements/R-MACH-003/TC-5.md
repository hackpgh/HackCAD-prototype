---
id: TC-5
title: Own values, no side, and a size that grows
verifies: [C9, C10, C11]
---

GoogleTest and Qt Test.

**Given** a Ø22 bore with H7, a Ø22 circle in a sketch that is neither hole nor shaft yet, and a Ø22 shaft with g6,
**when** the bore gets +0.03 and 0, the panel opens on the circle, and the shaft becomes 130,
**then** the bore shows its own values beside H7 +0.021 / 0.000 with "Back to H7"; the panel asks "This is a hole / a shaft"; and the shaft still reads "Ø130 g6", with "Fits cover sizes above 0 and up to 120 mm".
