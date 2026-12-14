**Requirement.** Mill this board creates the milling job in one click and opens it in the CAM tab. The board side hands over a snapshot: the copper of each side, the holes grouped by diameter (jumper pads included), the outline, the thickness, the rules and bit, and a revision mark. The CAM side (F-CAM-8) makes the toolpaths from it.

- A single-sided board gives one setup, a double-sided board two, with registration pins for the flip.
- There is one G-code file per side. On a machine that can change tools mid-job, such as the Genmitsu with its bitsetter, the tool changes are inside that file.
- Design errors stop the job and are listed. Open connections only ask for confirmation.
- A gap too narrow for the bit is marked on the board with its width, so it can be fixed there.
- After any edit to the board, the job is marked as out of date and cannot be posted. Update job sends the new board and keeps the job's settings.

For the night light the operations are isolation, 0.9 mm drills (12 holes), 1.0 mm drills (30 holes), and the outline last.

**Rationale.** SRC-21#p14 writes one file per tool change. The developer's note SRC-31 replaces this: the Genmitsu's own controller changes tools mid-job and its bitsetter restores Z, so one file per side is enough, as SRC-16#p26 also says. An out-of-date job that could still be posted would mill the wrong board. Toolpaths, simulation and posting belong to the CAM requirements.

**Verification.** Core tests check the snapshot of both tutorial boards and the revision mark. A shell test clicks the button and reads the job. The stage gate is a milled night light.
