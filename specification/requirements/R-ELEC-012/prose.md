**Requirement.** The member picks a net and presses Assist. HackCAD routes that one net at the board's rules. If traces of other nets are in the way, it pushes them aside as long as they stay connected and keep their clearance. It never moves parts, hand-placed vias or locked traces.

On a two-layer board it may change sides through a via, but it prefers a path without one unless that is more than 1.5 times as long. The same board and net always give the same result. One net on a board like the handheld's (220 × 88 mm, 22 connections) takes at most 1 s and can be cancelled.

If there is no path, the board stays exactly as it was and the message names the nets in the way, with a button that unlocks those traces and looks again, or one that adds a second copper layer. Make jumper joins them with #129. A trace drawn by hand is locked, so it makes room only after it was unlocked. A successful route is one undo step, and its bends can be moved afterwards.

**Rationale.** Routing 22 connections by hand was rated a high-severity problem for novices (UF-56, SRC-19#p27). The same push-aside routine is used later for live traces. The grid, the 1.5 factor and the times are assumed.

**Verification.** Core tests route through a narrow gap, against a locked wall, and time a generated board. A shell test does step 7 of the handheld tutorial.
