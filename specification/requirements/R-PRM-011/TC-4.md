---
id: TC-4
title: Something else on the clipboard
verifies: [C7]
---

Framework: GoogleTest.

**Given** the text "hello" and a cut-off set.

**When** each is pasted.

**Then** both are refused with "This isn't a set of parameters", and the project's hash is unchanged.
