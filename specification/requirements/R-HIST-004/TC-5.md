---
id: TC-5
title: No face without a name
verifies: [C8, C9, C12]
---

GoogleTest `names.every_step_names_every_face`, repeated for every registered step type.

**Given** one small part per step type, and one step type in the test build that leaves a face unnamed.

**When** each is evaluated.

**Then** no real step type leaves a face unnamed or weak in its small part. Where a name would be built from a list of names longer than 256 characters, as in the 40 fillets of GoogleTest `names.of_rounded_edges_and_corners`, the list is a checksum and the name stays under 400 characters (C12). The test step yields a weak name such as `teststep-1/unnamed#1` and a log line.
