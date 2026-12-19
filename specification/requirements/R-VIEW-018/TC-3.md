---
id: TC-3
title: The setting turns the automatic move off
verifies: [C3, C4, C5]
---

Framework: Qt Test.

**Given** a member's settings never changed, and the part of R-VIEW-017 TC-1 with the view turned so that Extrude 2 is off to the left.

**When** the Navigation page of Settings is opened; the checkbox is unchecked; Extrude 2 is chosen; Shift+F is pressed; the settings are read again after the window is made anew.

**Then** the checkbox "Bring a chosen step into view" is checked at first, with the line "When you choose a step, the view moves to it without zooming in. Shift+F does it any time." under it; with it unchecked, choosing Extrude 2 leaves the camera as it was, and Shift+F then centres it; the unchecked choice is read back, and is not in the project file.

Test: `settings_test` `bringStepIntoViewSetting` and `viewport_step_framing_test` `settingOff`.
