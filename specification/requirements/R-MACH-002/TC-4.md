---
id: TC-4
title: Sizes without a tolerance
verifies: [C8, C9]
---

GoogleTest.

**Given** a part with a pattern, a thread, a measuring sketch dimension and a hole made for a part that goes in, and an imported dimension on a sheet,
**when** each of them is given ±0.1,
**then** each is refused with its own reason, and the document stays as it was.
