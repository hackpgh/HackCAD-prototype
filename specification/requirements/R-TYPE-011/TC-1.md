---
id: TC-1
title: Defaults and choice
verifies: [C1, C2, C3]
---

Qt Test, shell.

**Given** a new member.
**When** the toolbar is read; guided mode is turned off and on; "Hide tool pictures" is clicked; guided mode is turned off and on; and the pointer rests on Fillet for 400 ms and then 600 ms.
**Then** cards show at first, buttons with guided mode off, cards again; after the click, buttons in every case; and Fillet's card shows after 500 ms, not at 400 ms.
