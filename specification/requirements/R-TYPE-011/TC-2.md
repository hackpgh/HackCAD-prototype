---
id: TC-2
title: One offer
verifies: [C4, C5]
---

Qt Test, shell.

**Given** pictures shown and every tool on the bar used 20 times except one used 19 times.
**When** that one is used; "Keep them" is clicked; and every tool is used 20 more times.
**Then** the offer shows once, after the 20th use; the cards stay; and no second offer shows.
