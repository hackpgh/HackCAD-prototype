---
id: TC-2
title: Starting the slicer
verifies: [C3, C4, C5, C6]
---

Qt Test, shell, with a stand-in program that records its arguments.

**Given** the stand-in registered as Bambu Studio, and the Bambu P1S + AMS as the printer.
**When** "Save and open" is clicked; then the stand-in is removed and it is clicked again.
**Then** "Bambu Studio" was proposed; the stand-in got the path of a complete, readable file; the second time the file is saved and the message names its folder and offers "Choose the program…".
