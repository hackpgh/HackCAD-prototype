---
id: TC-6
title: Fast says that it is above the published feed
verifies: [C15]
---

**Runner.** GoogleTest (core) and Qt Test (shell)

**Given** the bit of TC-1 with 1800 mm/min from its chip load, on machines that allow 5000, 2000, 1800 and 1500 mm/min; and in the panel a bit with a named source for its numbers, and one without.

**When** Fast is chosen on each, and then Gentle and Normal.

**Then** Fast is 25 % above on the first machine, 11 % on the second, and nothing is said on the other two or for Gentle and Normal. The panel says "Fast: 25 % above the published feed" with that feed below the field of the feed; for the bit without a source it names the chip load of the bit instead of a published feed.
