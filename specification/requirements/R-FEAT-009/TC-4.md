---
id: TC-4
title: Every tool
verifies: [C1, C7]
---

Qt Test, one run for each solid tool on the Model toolbar.

**Given** a prepared part with a fitting selection.

**When** the tool is started, its main value typed, Esc pressed; then the same with Enter.

**Then** a ghost appears within 1 s of the first input; Esc leaves no trace; Enter adds exactly one step (one group for Two-part enclosure).
