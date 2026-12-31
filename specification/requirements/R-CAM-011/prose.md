**Requirement.** An outline cut releases the part, so tabs keep it attached to the blank until the member cuts them by hand.

- The toolpath engine must cut outside the line for an outer outline and inside for an opening, offset by the tool's radius, with no more than 0.02 mm cut into the part.
- The toolpath engine must add tabs by default to every through cut that would release a piece: four tabs, 6 mm wide and 2 mm high, spaced evenly and kept out of corners; at most half of the stock's thickness high, and fewer where four do not find room.
- The toolpath engine must lift the tool over each tab so that its full width and height remain, measured after the tool's radius has been taken into account.
- The toolpath engine must warn when tabs are turned off on a cut that releases a piece, and must keep the warning on the operation and on the setup sheet.
- The toolpath engine must refuse tabs higher than the stock or so wide that they touch each other.
- The toolpath engine must lead in and out of the cut along a ramp of at most 3 degrees that stays outside the part.

**Rationale.** A part that comes loose can be thrown by the bit. The four 6 x 2 mm tabs are assumed for sheet goods up to 19 mm.

**As built (#92).** The warning about missing tabs stands on the operation. The setup sheet is not built yet; it takes the warning from the same data.

**Verification.** GoogleTest measures the remaining stock after the cut. After the outline the part is joined to the blank by four tabs of the stated size.
