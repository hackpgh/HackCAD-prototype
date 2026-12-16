---
id: TC-5
title: No face without a name
verifies: [C8, C9]
---

GoogleTest `names.every_step_names_every_face`, repeated for every registered step type.

**Given** one small part per step type, and one step type in the test build that leaves a face unnamed.

**When** each is evaluated.

**Then** no real step type leaves a face unnamed or weak in its small part. The test step yields a weak name such as `teststep-1/unnamed#1` and a log line.
