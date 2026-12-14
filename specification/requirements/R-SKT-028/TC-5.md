---
id: TC-5
title: Sizes above zero
verifies: [C8]
---

Framework: GoogleTest.

**Given** a line of length 50 with a driving length.

**When** the value is set to 0, and then to −5.

**Then** both are refused with "This size must be more than 0", and the length is 50.
