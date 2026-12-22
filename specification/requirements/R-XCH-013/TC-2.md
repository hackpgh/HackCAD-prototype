---
id: TC-2
title: Choices are kept
verifies: [C4, C5]
---

Qt Test, shell.

**Given** the panel in the cutting file sheet.
**When** one label is set to Score, the file is exported, the app is restarted, and the sheet is opened again.
**Then** the same label is Score, the profile is "HackPGH laser", and the file had that label on SCORE.

The dialog's side is `tests/shell/cutting_dialog_test.cpp`; `src/shell/cutting_job.cpp` (the profiles, the options as JSON, the report, closing gaps, writing the file and the operation chosen for a contour) has `tests/shell/cutting_job_test.cpp`.
