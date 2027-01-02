---
id: TC-6
title: Holes drawn as rings
verifies: [C16, C17]
---

**Runner.** GoogleTest (core) and Qt Test (shell)

**Given** files of holes with circles of 1 mm and lines of 0.05, 0.1 and 0.3 mm, as SVG circles, as DXF polylines of two arcs and as a filled circle with a line around it.

**When** each is imported, without a choice and with each of the three.

**Then** the thin line says nothing; the line of 0.1 mm gives a hole of 1 mm and a note with the place and the three sizes; the line of 0.3 mm makes no job until one is chosen, and then gives 0.7, 1 or 1.3 mm; a choice that leaves nothing of a hole is refused. A newer file of the same name is read the same way, also after the project was saved and opened again; another file is asked about, and a choice made now counts more than an older one.
