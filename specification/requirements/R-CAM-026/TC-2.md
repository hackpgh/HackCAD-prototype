---
id: TC-2
title: Empty block
verifies: [C3, C4, C8]
---

**Runner.** GoogleTest (core)

**Given** a profile in the mode "one file per setup" with every value except the bit-change block, and jobs with one and with three bits.

**When** each is posted.

**Then** both are refused with "the bit-change commands have not been set up", no file is written, and the text M6 appears nowhere.
