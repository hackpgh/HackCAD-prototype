**Requirement.** Two of the icons under the corner widget (R-VIEW-015), a hand for "Pan" and turning arrows for "Orbit", make the left button move the camera: while one is on, a left drag pans or orbits exactly as the middle button would, nothing is selected or highlighted, the pointer shows the mode, and the hint bar says how to stop. A second click, Esc, starting a tool, changing workspace or opening another project ends it; that Esc keeps the selection. The middle button, the wheel, the trackpad and Option + left drag still work as always.

**Rationale.** The developer asked for a pan tool (SRC-34): a visible control any member finds, which needs no middle button and no modifier knowledge, and which never clashes with selection because selection is off while it is on. Option + left drag (R-VIEW-002.C12) is the fast way for those who know it.

**Verification.** Qt Test with simulated input, reading the camera, the selection, the cursor and the hint bar.
