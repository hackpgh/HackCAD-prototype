---
id: TC-1
title: Two members, one computer
verifies: [C1, C2, C3, C5]
---

Qt Test, shell.

**Given** empty profile folders for Ana and Ben.
**When** Ana starts the app, presses G and saves a project; then Ben starts it; then Ana starts it on "another computer" with the same profile folder.
**Then** guided mode is on at Ana's first start, on for Ben, and off for Ana the second time; and Ana's project file contains no setting.
