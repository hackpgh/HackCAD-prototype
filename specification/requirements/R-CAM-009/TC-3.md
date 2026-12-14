---
id: TC-3
title: The model changes
verifies: [C6, C7, C8, C9]
---

**Runner.** GoogleTest (core)

**Given** a pocket 9.525 mm deep and a through hole in 19.05 mm stock.

**When** the pocket is made 6 mm deep, and then its feature is deleted.

**Then** the operation's depth becomes 6 mm, and then the operation is marked as a problem with its bit and feeds kept; the through hole ends at Z -19.55 mm.
