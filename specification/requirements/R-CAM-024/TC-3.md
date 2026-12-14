---
id: TC-3
title: No room for the safe height
verifies: [C4, C5]
---

**Runner.** GoogleTest (core)

**Given** 60 mm thick stock with a 20 mm high clamp and a through cut, on a machine with 76 mm of Z travel.

**When** it is posted.

**Then** it is refused, and the needed 90.5 mm and the available 76 mm are named.
