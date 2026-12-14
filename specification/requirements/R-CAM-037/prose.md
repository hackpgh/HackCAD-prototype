**Requirement.** Copper-clad is never perfectly flat. Its height is measured on a grid, and the isolation cut follows it. A machine with a probe measures by itself; without one the member lowers the bit by hand at each point.

- The toolpath engine must offer a grid of 5 x 3 points by default, from 2 x 2 to 20 x 20, over the area to be isolated.
- The G-code post must write a probing file only for a profile with probe support and a probe block in its template, and must use the manual Z-touch steps otherwise.
- The G-code post must move between probe points at the safe height, and must limit each probing move to 3 mm below zero, with the spindle off.
- The toolpath engine must accept results from a file with X, Y and Z per line, or typed values, and must refuse results that are not finite, that do not match the grid within 0.5 mm, or that are more than 1.5 mm from zero.
- The toolpath engine must correct Z by bilinear interpolation between the points, dividing moves so that the error is at most 0.01 mm, and must apply the height map only to isolation cuts.
- The toolpath engine must not extrapolate beyond the grid; the job is refused when isolation lies outside it.
- The G-code post must block posting while a height map is on and incomplete, and must discard the height map when the zero, the blank or the machine changes.

**Rationale.** UF-63 asks for the fallback without a probe, and SRC-19#p25 uses a 5 x 3 grid on the Genmitsu, whose profile records a probe. Which probe command the space's own controller expects is as unknown as its bit-change command, so it too must come from the template; until then the manual steps are used. A map of another blank is worse than none. The limits are assumed.

**Verification.** GoogleTest with a tilted plane and wrong results; a manual test on the machine. On a tilted test plane, the isolation's depth below the surface stays the same over the whole board.
