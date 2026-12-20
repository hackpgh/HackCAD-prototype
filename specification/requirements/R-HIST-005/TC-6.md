---
id: TC-6
title: No fingerprint, no candidates
verifies: [C14]
---

Framework: GoogleTest (resolver.is_lost_without_a_fingerprint).

**Given** the plate with a fillet whose pick has no stored fingerprint, as a file that never had a complete rebuild stores it, and the outline of the sketch under it drawn again.

**When** the part is built.

**Then** the name is lost, with no candidates, and the step is failed; with a fingerprint stored, the same change is only likely, with candidates.
