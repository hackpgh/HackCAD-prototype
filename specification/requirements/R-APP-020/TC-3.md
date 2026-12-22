---
id: TC-3
title: Links only on a click
verifies: [C5]
---

Qt Test with a fake browser handler.

**Given** the update check found a newer version, so that page "Network" of the settings shows "Open the release page" (DLG-SHELL-03.S5). No library part has a datasheet link: R-LIB-001 C3 keeps a part to the fields that describe it.
**When** the page is shown, and then the button is clicked.
**Then** the handler is not called on showing; it is called once, after the click, with the release page's https address.
