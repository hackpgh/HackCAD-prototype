---
id: TC-2
title: Leave without choosing
verifies: [C4]
---

Framework: Qt Test.

**Given** the chooser open.

**When** Esc is pressed; it is opened again and the canvas is clicked elsewhere.

**Then** the document's hash is unchanged.
