---
id: TC-1
title: Genuine, changed and unknown
verifies: [C1, C2]
---

GoogleTest, test keys.

**Given** an installed library 1.0 and the packages: 1.1 signed with the test key; 1.1 with one byte changed at the start, middle and end; 1.1 unsigned; and 1.1 signed with another key.
**When** each is installed on a fresh copy; then the other key is added by the admin and the last one is installed again.
**Then** the first succeeds; the changed, unsigned and unknown-key ones are refused as "changed", "not signed" and "unknown signer" with library 1.0 byte-identical; and the last attempt succeeds.
