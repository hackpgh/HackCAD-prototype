---
id: TC-2
title: Menu follows the token
verifies: [C3, C4]
---

Qt Test, shell, fake server.

**Given** no token.
**When** the Help menu is opened; a token the server refuses is saved; then one it accepts; then "Remove token" is clicked; then the server is switched off and a token is saved, answering "Cancel" and, at a second try, "Save"; with the Help menu opened after each.
**Then** "Report a problem" is missing, missing, present, missing, missing and present, with no restart.
