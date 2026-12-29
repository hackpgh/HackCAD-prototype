**Requirement.** Four project types ship as data files: Woodworking, 3D print, Electronics and Machining. Each gives start templates, default units, the order of toolbar groups and library shelves, the tool sets it includes, a drawing template and default exports. It also has one line that describes it on the start screen.

| | Woodworking | 3D print | Electronics | Machining |
|---|---|---|---|---|
| Units | inch fractions | mm | mm | decimal inches |
| Shelves | Lumber, Sheet goods, Hardware, Router bases | Printer profiles, Hardware | Boards, Components, Controls, Power, Motion | Metal stock, Profiles, Motion, Hardware |
| Exports | PDF, CSV, DXF | STL, 3MF | G-code, STL | PDF, DXF, STEP |
| Tools first | cut from stock, panel from boards, joinery, cabinet, drawers, arrange, exploded view | split with pins, shell, draft, fits, colour, orient | board, place part, route, enclosure | hole wizard, thread, pocket, chamfer, tolerance |

Five tool sets can be added to any type: Motion, Electronics, CNC toolpaths, 3D print and Casting. Electronics is already part of the electronics type, and 3D print of the 3D print type. IDs of tools or shelves that do not exist yet are ignored and logged once, so a profile can be complete before every tool is built.

Decimal inches for machining is assumed, because the design allows inches or millimetres and the cast-frame tutorial switches to millimetres. The shelf lists combine the design document's table with what the tutorials show.

**Rationale.** Types as data keep one core for four crafts (SRC-15#p45).

**Verification.** GoogleTest reads the shipped files.

**Common tools (SRC-38, #243).** A profile lists only its own tools; the tools every craft uses are one shared list (R-TYPE-017), shown before them.
