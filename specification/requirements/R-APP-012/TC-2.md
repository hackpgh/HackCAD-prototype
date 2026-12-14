---
id: TC-2
title: Limits and privacy
verifies: [C4, C5, C6]
---

GoogleTest.

**Given** an open project at `/Users/sam/secret/bracket.hackcad` and the token `ghp_TEST`.
**When** reports are built with the titles "", "   ", one of 300 characters, and "Ask @sam", the last with the notes "cc @hackpgh/admins".
**Then** the first two are refused with "Give the report a title"; the third has 256 characters; the last contains no `@` directly followed by a letter; and no report contains `secret`, `bracket`, `/Users` or `ghp_TEST`.
