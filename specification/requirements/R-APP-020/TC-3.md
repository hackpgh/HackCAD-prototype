---
id: TC-3
title: Links only on a click
verifies: [C5]
---

Qt Test with a fake browser handler.

**Given** a library part with a datasheet link.
**When** the part is inserted and selected, and then its link is clicked.
**Then** the handler is called once, only after the click, with that address.
