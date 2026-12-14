---
id: TC-1
title: Three modes
verifies: [C1, C2, C6]
---

GoogleTest and Qt Test.

**Given** a project with a bracket, and a library gear with process print and a bore as its footprint.

**When** the gear is inserted once in each mode, and a NEMA 17 (bought) as Part; parts list and STL export of everything are requested.

**Then** the list has two gears and one motor; the export has the bracket with one bore and the gear inserted as Part, and no motor; the panel's line for Footprint reads "Footprint: cuts its holes into the part it sits on · in the parts list, not exported".
