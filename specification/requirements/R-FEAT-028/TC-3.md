---
id: TC-3
title: Missing font and editing
verifies: [C4]
---

GoogleTest and Qt Test.

**Given** a project with text in a font that the second computer does not have.

**When** it is opened there; then the text is edited to TOASTER.

**Then** the solid is unchanged on opening; on editing, the member is told that the font is missing and which one is used instead.
