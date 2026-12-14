**Requirement.** Before a DXF or SVG file is written, the outlines are checked. Ends at most 0.001 mm apart are joined silently, because that is rounding noise. The check then counts closed and open outlines and shows each gap with its size. "Join" closes gaps under 0.01 mm at once and asks about larger ones. Open lines are exported only after the member confirms. If a kerf (the width of the cut) is given, cut lines move by half of it: outlines outward and holes inward, so that the part comes out at its drawn size. Score and engrave lines do not move. An outline that vanishes or crosses itself because of the kerf must be changed or left out first. Lines that cross or lie on top of each other are reported too, since they would be cut twice. The model itself never changes.

The sources give two limits, 0.001 mm (SRC-15#p52) and 0.01 mm (SRC-16#p19). They apply to different things: the first to silent joining, the second to the Join button.

**Rationale.** An open outline is usually discovered at the laser, after the sheet is ruined.

**Verification.** GoogleTest on prepared outlines, Qt Test on the sheet.
