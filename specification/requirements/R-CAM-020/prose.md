**Requirement.** The simulation runs every move of every setup against the real blank, the finished part, the bit with its holder, the workholding and the machine's travel. It reports six kinds of problem, and only a complete run with no findings counts as a pass.

- The simulation must report a gouge where the tool cuts more than 0.1 mm into the finished part.
- The simulation must report uncut stock where more than 0.1 mm is left in a place that an operation was to clear, and must list the rounding that the chosen bit leaves in inside corners as a note, not as a finding.
- The simulation must report every rapid move during which any part of the tool or the holder touches stock that is still there at that moment.
- The simulation must report a tool that is too short when the cut is deeper than its cutting length, or when its shank or holder touches the stock or the part.
- The simulation must report contact, or a distance of less than 2 mm, between the moving tool or holder and the workholding.
- The simulation must report travel exceeded when the distance between the highest and lowest coordinate in X, Y or Z, counting the retracted moves and the zero point itself (where the bit is touched off), is greater than the machine's travel.
- The simulation must give each finding its kind, its setup, its operation, its move, its place and its size.
- The simulation must check every move with a cell size of 0.1 mm or less, whatever the playback speed is, and must give the same findings with and without a GPU.
- The simulation must store with its result a fingerprint of every input (stock, part, workholding, zero, setups, operations, tools, feeds, toolpaths and machine profile), and must report "not simulated" if the run was cancelled, failed or ran out of memory.
- The app window must move the scrubber, the view and the selected operation to a finding when it is clicked.

**Rationale.** This check decides whether G-code may be written, so it runs in the core at a fixed precision and does not depend on what the screen can draw. A cancelled or partial run must never look like a pass. The six kinds are from SRC-15#p54; **assumed:** the 0.1 mm limits and the 2 mm distance from clamps. The travel check compares sizes only, because HackCAD does not know where zero lies on the machine.

**Verification.** GoogleTest keeps a pair of jobs for each kind, one wrong and one right, and runs them with the GPU switched off as well. Cancelled and failed runs are tested as "not simulated". A job made to contain each problem is caught, and its corrected twin is clean.
