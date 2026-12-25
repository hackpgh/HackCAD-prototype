---
id: TC-1
title: From request to shelf
verifies: [C1, C2, C3, C4]
---

GoogleTest with two temporary folders, one of them read-only for the member.

**Given** member, second member and admin, in a space with "Ask for approval" on.

**When** the member sends a bin; the second member looks; the admin returns it without a reason, then with one; the member sends it again and the admin approves.

**Then** the second member sees it only after the approval; returning without a reason is refused; the reason reaches the owner.
