**Requirement.** The check looks for surfaces that face down at more than 45° from vertical, and shows them red and hatched. A surface at exactly 45° is fine; half a degree of tolerance avoids false alarms from rounding. Surfaces lying on the bed do not count, nor do specks under 1 mm². The result reads "Supports: none needed" or "Supports needed: 2 areas". Where an overhang sits above another part of the same body, the note suggests tree supports, because ordinary ones would scar the surface below. A printer profile can set another angle.

**Rationale.** 45° is the tutorials' rule (SRC-24#p23), and the bin's 45° label tab must pass (SRC-25#p10). Tree supports under an inner ledge come from SRC-19#p23. The 0.5°, 0.05 mm and 1 mm² tolerances are assumed. Short bridges that a printer can span are still marked: the slicer decides.

**Verification.** GoogleTest on wedges with exact angles; Qt Test for the message and the hatching.
