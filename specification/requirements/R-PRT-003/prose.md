**Requirement.** Every body that will be printed is compared with the printer's build volume, in the orientation chosen for it and turned a quarter turn if that helps. If it fits, the status bar says so, for example "fits the Prusa MK4 (250 × 210)". If not, it says which direction is too long and by how much, outlines the body in red, and offers Split for printing and Orient; if standing it another way would do, it says "fits if turned". The check runs again after each change to the body, its orientation, its process or the printer. Without a printer it asks for one.

**Rationale.** The member should learn this while the part grows, not at the printer (SRC-25#p6). The comparison allows 0.01 mm of rounding (assumed). A body that would only fit diagonally is reported as too big; members can turn it by hand in the slicer.

**Verification.** GoogleTest on boxes of known size; Qt Test for the status line.
