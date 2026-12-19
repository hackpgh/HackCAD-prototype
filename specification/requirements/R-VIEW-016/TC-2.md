---
id: TC-2
title: The step follows the zoom and the units
verifies: [C3, C4, C6]
---

Framework: Qt Test.

**Given** the project of TC-1 in inch fractions, and a new 3D print project in millimetres, each viewed from the top.

**When** each view is zoomed so that 1 in, and then 10 in, is about 100 px on screen; and the same for 10 mm and 100 mm.

**Then** neighbouring lines are at least 20 px apart in every case and the step is the smallest unit step that allows it; the status bar reads "in · 1/32 · grid 1/4 in" or the step chosen, and "mm · 0.01 · grid 10 mm" or the step chosen, and changes with the zoom; the grid covers 1.5 times the view's diagonal about the view's centre on the plane and fades over its outer quarter.

Test: `viewport_grid_test` `stepsThatStayApart` (also at 200 %); the status bar text alone, `status_bar_test` `theStepOfTheGrid`.
