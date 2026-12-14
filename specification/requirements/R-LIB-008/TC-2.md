---
id: TC-2
title: Broken part and earlier version
verifies: [C5, C7]
---

GoogleTest.

**Given** a request whose second size fails, and an approved version 1 of another part.

**When** approval of the first is tried; version 2 of the other is approved and version 1 brought back.

**Then** the first stays a request with the failing size named; version 1 is on the shelf again.
