---
id: TC-2
title: Simplified and said so
verifies: [C4, C5, C7]
---

**Runner.** Qt Test (shell)

**Given** a folded Gantry of 24 parts while another part is edited.

**When** it is drawn, and then selected.

**Then** the status block reads "Simplified: Gantry", its box is within 1% of the real one, and full detail returns on selection.
