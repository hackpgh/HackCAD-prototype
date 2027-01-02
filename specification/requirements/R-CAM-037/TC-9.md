---
id: TC-9
title: A height that stands out
verifies: [C22, C26]
---

**Runner.** GoogleTest (core); Qt Test (shell)

**Given** a flat board and a twisted one, each with one height of −0.05 that was typed in inches instead of mm, typed or loaded, at the edge, in a corner and in the middle.

**When** the job is posted, the height is confirmed, one beside it changes, and it is measured again.

**Then** no G-code is given before it is confirmed or measured again; a change beside it takes the confirmation back; the twisted board alone is not asked about; the lowest and the highest height stand in mm in the notes and the heading, in inches too for a machine in inches.
