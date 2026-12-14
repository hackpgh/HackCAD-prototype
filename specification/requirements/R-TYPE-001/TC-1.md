---
id: TC-1
title: Contents of the shipped profiles
verifies: [C1, C2, C3, C4, C5]
---

GoogleTest, core.

**Given** the profile files in the app's resources.
**When** they are loaded.
**Then** there are exactly four with the IDs listed; none has an empty name, toolbar, shelf list, drawing template or export list; and units, shelves and exports equal the table in order.
