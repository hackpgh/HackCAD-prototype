---
id: TC-2
title: The plane buttons
verifies: [C2, C3, C4]
---

Framework: Qt Test.

**Given** the project of TC-1 with nothing selected and the Sketch tool waiting.

**When** the pointer rests on "Front (XZ)", then Tab moves the focus to "Right (YZ)", then "Front (XZ)" is clicked; then the tool is started again and Enter is pressed on "Top (XY)".

**Then** the hint bar holds the three buttons with their tooltips; the Front plane is lit while its button is hovered and the Right plane while its button has the focus; the click opens a sketch attached to the Front plane (normal −Y, R-SKT-005 C9); Enter opens one on the Top plane; the buttons are gone once a sketch is open.
