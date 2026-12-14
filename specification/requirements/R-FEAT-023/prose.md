**Requirement.** The member picks the part that goes in and how it should feel:

| Fit | Feel | Size of the opening |
|---|---|---|
| Clearance | drops in | part + `printer.clear` per side (0.25 mm) |
| Running | turns freely | part + `printer.run` per side (0.22 mm) |
| Slip | slides by hand | part + `printer.slip` per side (0.2 mm) |
| Press | is pressed in | diameter or width − `printer.press` (0.05 mm) |

The project stores "Press, 608 bearing" and not 21.95, so another bearing, another printer or a tuned gap changes the hole. Parts that are milled or cut use the gaps of the machine, and those of the material if the profile has them. Without a printer the built-in defaults above apply, and the panel says so. The panel always shows the part's size, the gap and the result.

**Rationale.** The right gap belongs to the printer and not to the model (SRC-15#p21, SRC-18#p26). The press value is a difference in diameter, as the tutorial's bearing shows: 22 becomes 21.95 (SRC-27#p15). `printer.run` is named by SRC-18#p26; its default is assumed and lies between Slip and Clearance, the order SRC-18 gives.

**Verification.** Measurements with two printer profiles.
