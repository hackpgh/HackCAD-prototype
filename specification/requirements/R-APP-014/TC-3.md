---
id: TC-3
title: Preview and kept text
verifies: [C5, C6, C7]
---

Qt Test, shell, fake server answering 503.

**Given** the form with the title "Fillet crashes" and some notes.
**When** one more word is typed, the report is sent and fails, the form is closed and reopened, and then the repository is set to `nonsense`.
**Then** the preview contained the new word and "tester-report" in `hackpgh/HackCAD-prototype`; the reopened form has the same text; the repository field shows "Use the form owner/name" and keeps its old value.
