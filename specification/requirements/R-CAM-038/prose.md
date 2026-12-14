**Requirement.** One action on a board designed in HackCAD makes the whole job and keeps it in step with the board.

- The toolpath engine must make a complete job from a board with one action: the space's board-milling machine, copper-clad stock of the board's thickness with a margin of at least 12.35 mm if pins are needed, the zero, and the operations of the board sequence.
- The toolpath engine must choose the machine that the space library marks for circuit boards, and must ask when there is none or more than one.
- The toolpath engine must make the affected operations again when traces, holes, the outline or the board's rules change, keeping the member's changes to bits, feeds, passes and tabs.
- The toolpath engine must mark the simulation out of date after every change to the board's geometry.
- The toolpath engine must keep a job for viewing after its board was deleted, and must refuse to post such a job.
- The G-code post must write the board's job as one file per side with the bit changes inside it for a profile in the mode "one file per setup", and must refuse a board's job while its machine profile is not Ready.

**Rationale.** SRC-16#p26 and SRC-19#p25 describe the one action. One file per side (SRC-16#p26) replaces the file per bit of SRC-21#p14 on machines that can change bits during a job. On a machine whose profile is incomplete, the job can be planned and simulated, but not posted. No machine is marked for boards until the space marks one, so HackCAD asks.

**Verification.** GoogleTest with both boards and a test profile that is Ready; Qt Test for the link. The handheld's double-sided board goes from one click to two clean setups.
