---
id: TC-4
title: The switch in Settings
verifies: [C8]
---

Framework: Qt Test.

**Given** a reachable space folder, once for an admin and once for a member who may not write to its approved folder.

**When** Settings is opened on Files; the admin ticks "Ask for approval" and the member publishes a part; the admin approves it.

**Then** the box is not ticked at first; the member sees it disabled with the reason; the button in the publish dialog then says "Send for approval"; the badge appears with 1 and is gone after the approval.
