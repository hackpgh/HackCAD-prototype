**Requirement.** The member sees the blank turn over, reads in words which edge goes where, and finds the same words on the printed sheet.

- The viewport must show the blank turning about the chosen axis in 1 to 2 s with its front edge marked, and for a turn on Y its left edge as well, and must repeat the animation on request.
- The app window must show three still pictures instead when the system asks for reduced motion.
- The toolpath engine must produce the flip's sentence from the axis: X, "Turn the blank over so that the front edge goes to the back."; Y, "Turn the blank over so that the left edge goes to the right."
- The app window must show the same sentence in the panel and on the setup sheet, and the result of the pin check beside it.
- The toolpath engine must produce a sentence of the same kind for a blank that is turned half round on the table, for one that stays as it lies, and for a first setup that cuts the underside.

**Rationale.** As built (#94), Replay is in the panel, the part stays where it is and is drawn faint while the blank turns over it, and the setup sheet is a preview on the screen, marked NOT READY TO RUN; it is printed with the rest of the sheet (R-CAM-023 and later). A two-sided job most often fails at the machine because the blank was turned the wrong way (SRC-20#p26). One sentence from one source cannot contradict itself.

**Verification.** Qt Test reads the sentences and compares the animation's last picture with setup B. The words, the animation and the second setup's coordinates describe the same turn.
