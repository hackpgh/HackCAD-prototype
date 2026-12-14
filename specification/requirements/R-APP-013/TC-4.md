---
id: TC-4
title: Cancel while sending
verifies: [C6]
---

Qt Test, shell.

**Given** a server that answers after 5 s.
**When** "Send report" is clicked, the viewport is orbited, and "Cancel" is clicked after 1 s.
**Then** the viewport turned during the wait, the form returns within 0.5 s with its text, and no success message follows.
