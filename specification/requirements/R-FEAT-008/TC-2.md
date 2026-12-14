---
id: TC-2
title: Within 100 ms
verifies: [C3]
---

GoogleTest benchmark on the hardware-floor runner.

**Given** the benchmark set: extrude, fillet of 4 edges, hole and shell on a 200-face body.

**When** each is previewed 100 times with changing values.

**Then** 95 of 100 previews of each tool arrive within 100 ms.
