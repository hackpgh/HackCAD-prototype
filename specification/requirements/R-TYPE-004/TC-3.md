---
id: TC-3
title: Responsive during work
verifies: [C7]
---

Qt Test `rebuild_test.nothingWaits`.

**Given** a rebuild that the test holds until all reactions were seen.

**When** a tab, a menu and a tree row are clicked.

**Then** each reacts while the rebuild is still running. The times are printed; `rebuild_test.howLongTheWindowStandsStill` prints the longest time between two turns of the event loop during a rebuild of more than a second.
