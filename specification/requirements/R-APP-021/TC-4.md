---
id: TC-4
title: Faulty files
verifies: [C8]
---

GoogleTest.

**Given** tutorial files whose step 2 points at the control `no_such_button`, or uses the condition `foo`.
**When** each is loaded.
**Then** both are refused with a message containing "step 2" and the faulty name.
