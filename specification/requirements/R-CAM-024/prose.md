**Requirement.** Every file, for every machine, follows the same rules of movement: it states its units first, it goes up before it goes across, it never crosses the blank at rapid speed unless it is clear of everything, and it ends with the spindle off and the bit raised. The finished text is read back and compared with the plan before it is saved.

- The G-code post must write the units (G21 for mm, G20 for inches), absolute distance (G90), the XY plane (G17), feed per minute (G94) and the work offset before the first movement, and must not switch units within a file.
- The G-code post must write numbers with a full stop as the decimal sign, without exponents or separators, whatever the computer's language is, with 3 decimals in mm and 4 in inches.
- The G-code post must set the safe height to 10 mm above the highest point of the stock and the workholding, and must refuse to post when that height does not fit the machine's Z travel together with the deepest cut.
- The G-code post must make the first movement of a file, and the first after every bit change, a movement in Z alone to the safe height.
- The G-code post must write a rapid movement in X or Y only at or above the safe height.
- The G-code post must lower the tool at rapid speed to no less than 2 mm above the stock's highest point at that place, and must use the plunge feed below that point.
- The G-code post must start the spindle at the operation's speed and wait at least 3 s before any movement below the safe height, and must write a feed with the first cutting movement after every start or bit change.
- The G-code post must end every file with a move to the safe height, the spindle stopped and the end of program, and must not move to a home or machine position.
- The G-code post must not write G28, G30, G53, G92, G10 or any tool length command (G43, G43.1, G49) itself; such commands may only come from the machine's template.
- The G-code post must apply the profile's axis directions and scales to every coordinate, must swap G2 and G3 when an odd number of the axes in the arc's plane is reversed, and must write arcs as straight moves within 0.005 mm when the scales of those two axes differ.
- The G-code post must read its finished text back with a separate interpreter, treating the template's bit-change and probe blocks as unknown movement after which the position must be stated again, and must write no file when any position differs from the plan by more than 0.01 mm, when a coordinate is beyond the checked extent, or when the text breaks any of this requirement's rules of movement.
- The G-code post must write all files of a post or none, replacing existing files only after the member agrees.
- The app window must propose the space's CNC folder for saving and let the member choose another.

**Rationale.** The sources ask for posting to be safe without naming each rule, so the rules are written out here. A comma in place of a full stop, a file in the wrong units, or an arc that turns the wrong way after an axis is flipped are known ways to crash a machine. Reading the file back guards against errors in the writer itself (SRC-29#p7 asks for comparison with a reference simulator). **Assumed:** the 10 mm and 2 mm heights, the 3 s waits and the 0.01 mm comparison.

**Verification.** GoogleTest posts a range of jobs and inspects the text with the separate interpreter; a faulty writer is simulated to show that nothing is saved. The manual test runs the first file in air. An independent reader of any posted file finds no rapid movement below the safe height except straight up or down, and ends with the spindle off.
