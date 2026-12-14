---
id: TC-2
title: Views follow the model
verifies: [C4, C5]
---

GoogleTest.

**Given** a saved and reopened sheet of a 50-feature part,
**when** its width changes from 100 to 120,
**then** the document holds no line geometry, the front view is 120 wide, and the update completes within 1 s on the CI reference machine.
