---
id: TC-1
title: Every released format still opens
verifies: [C1, C2]
---

GoogleTest, core; the samples live in the test folder, one per format version.

**Given** the sample files for format versions 0 up to the current one, each with its expected volumes in a side file.
**When** each is opened.
**Then** all open without an error with volumes within 0.001 % of the expected, and the number of migration functions equals the current format version.
