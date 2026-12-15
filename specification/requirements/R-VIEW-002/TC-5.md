---
id: TC-5
title: Wheel with modifiers and Option + left drag
verifies: [C10, C11, C12]
---

Qt Test, shell.

**Given** the 100 mm box in front view, in SketchUp style and then in Fusion style.
**When** one wheel notch is sent with Option (Alt), once on the vertical axis and once on the horizontal axis; one notch with Control; a left drag with Option (Alt); the same with Shift as well; and a left click with Option (Alt) on a face that moves 1 px.
**Then** each Option (Alt) notch turns the view by 15° ± 0.01° about the vertical, whichever axis carried it, with vertical edges still vertical; the Control notch moves the view by a tenth of the viewport's height ± 1 px without turning or zooming; the Option (Alt) drag orbits in SketchUp style and pans in Fusion style, and with Shift does the other; the Option (Alt) click selects the face and moves no camera; and on macOS the test sends the modifiers as Qt::AltModifier and Qt::MetaModifier, elsewhere as Qt::AltModifier and Qt::ControlModifier.
