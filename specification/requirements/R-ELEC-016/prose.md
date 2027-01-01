**Requirement.** Mill this board creates the milling job in one click and opens it in the CAM tab. The board side hands over a snapshot: the copper of each side, the holes grouped by diameter (jumper pads included), the outline, the thickness, the rules and bit, and a revision mark. The CAM side (F-CAM-8) makes the toolpaths from it.

- A single-sided board gives one setup, a double-sided board two, with registration pins for the flip.
- There is one G-code file per side. On a machine that can change tools mid-job, the tool changes are inside that file.
- Design errors stop the job and are listed. Open connections only ask for confirmation.
- A gap too narrow for the bit is marked on the board with its width, so it can be fixed there.
- After any edit to the board, the job is marked as out of date and cannot be posted. Update job sends the new board and keeps the job's settings.

For the night light the operations are isolation, 0.9 mm drills (8 holes), 1.0 mm drills (30 holes), 1.2 mm drills (2 holes of the button), and the outline last.

**As built (#125).** The counts above are those of the night light that comes with HackCAD; a jumper (R-ELEC-018) adds its two holes of 0.9 mm and its two pads, which the isolation leaves whole, and makes the job out of date. Copper on a board is traces, pads and vias; there are no filled areas and no copper text. The revision mark counts what is milled: copper with its nets, holes, outline, cut-outs, thickness, rules, bit and depth, rounded to 0.00001 mm; names and silkscreen do not count, and undoing the edit makes the job current again. The gaps are worked out from the board as it is now, also before the job is updated. Update job brings back an operation that the member deleted (switching it off keeps it off). When copper comes to a side that had none, or the last copper leaves a side, the job needs other setups, so HackCAD asks before it makes the job anew. What the job leaves out is listed with its place and does not stop the job. Mill this board never makes a second job for a board that has one.

A board that is linked from KiCad or a STEP file is not milled from here, as HackCAD does not know its copper. Its copper layers can be imported as files instead.

**Rationale.** SRC-21#p14 writes one file per tool change. SRC-16#p26 writes one file per side with pauses for the tool changes, which is enough on a machine that can change tools during a job; the other way stays for machines that cannot. An out-of-date job that could still be posted would mill the wrong board. Toolpaths, simulation and posting belong to the CAM requirements.

**Verification.** Core tests check the snapshot of both tutorial boards and the revision mark. A shell test clicks the button and reads the job. The stage gate is a milled night light.
