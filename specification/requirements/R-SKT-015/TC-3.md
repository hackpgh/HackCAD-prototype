---
id: TC-3
title: Esc goes one step at a time
verifies: [C5]
---

Framework: Qt Test.

**Given** a sketch with one line selected and the Circle tool active.

**When** Esc is pressed three times.

**Then** after the first, no tool is active; after the second, nothing is selected; after the third, the sketch is closed.
