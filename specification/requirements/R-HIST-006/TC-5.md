---
id: TC-5
title: Saved as broken
verifies: [C8]
---

GoogleTest.

**Given** a document with a likely reference (a line drawn again) and a lost one (its maker is suppressed).

**When** it is saved, reopened and evaluated.

**Then** the same references are likely and lost, with the same candidate, score and reason. After the suppressed step is switched on, the lost one is found and the likely one is still likely.
