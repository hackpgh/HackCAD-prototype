---
id: TC-1
title: On every panel
verifies: [C1]
---

Framework: Qt Test.

**Given** a block with a body selected, and the yes/no parameters magnets and lid.

**When** every feature panel of the window is shown, and each tool (Extrude, Fillet, Chamfer, Hole, Pattern, Mirror, Combine, Shell, Draft, Split, Fits, Revolve, Sweep, Loft) is started.

**Then** the last row before OK and Cancel is Condition on Always, and the choices are Always, magnets = yes, magnets = no, lid = yes, lid = no and New yes/no parameter.
