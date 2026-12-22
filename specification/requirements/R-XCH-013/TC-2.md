---
id: TC-2
title: Choices are kept
verifies: [C4, C5]
---

Qt Test, shell.

**Given** the panel in the cutting file sheet.
**When** one label is set to Score, the file is exported, the app is restarted, and the sheet is opened again.
**Then** the same label is Score, the profile is "HackPGH laser", and the file had that label on SCORE.

Coverage note (audit #320): `src/shell/cutting_job.cpp`, which takes the contours and writes the file for the dialog, has no test of its own; `tests/shell/cutting_dialog_test.cpp` reaches it only through the dialog.
