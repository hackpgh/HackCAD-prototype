---
id: TC-1
title: Heights
verifies: [C1, C2, C3, C4, C5, C6]
---

**Runner.** GoogleTest (core)

**Given** a job with cuts down to -19.55 mm and clamps 25 mm above the stock.

**When** it is posted as a dry run and as a real job.

**Then** every Z is 54.55 mm higher, the lowest is +35 mm, X, Y, feeds and changes are the same, there is no M3 or M4, the first comment reads DRY RUN and the name ends with -DRYRUN.
