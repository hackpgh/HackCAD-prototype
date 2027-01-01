**Requirement.** One action on a board designed in HackCAD makes the whole job and keeps it in step with the board.

- The toolpath engine must make a complete job from a board with one action: the space's board-milling machine, copper-clad stock of the board's thickness with a margin of at least 12.35 mm if pins are needed, the zero, and the operations of the board sequence.
- The toolpath engine must choose the machine that the space library marks for circuit boards, and must ask when there is none or more than one.
- The toolpath engine must make the affected operations again when traces, holes, the outline or the board's rules change, keeping the member's changes to bits, feeds, passes and tabs.
- The toolpath engine must mark the simulation out of date after every change to the board's geometry.
- The toolpath engine must keep a job for viewing after its board was deleted, and must refuse to post such a job.
- The G-code post must write the board's job as one file per side with the bit changes inside it for a profile in the mode "one file per setup", and must refuse a board's job while its machine profile is not Ready.
- When the job is made again, the toolpath engine must make the registration pins anew when one stands in or too near the board or its copper, or in the way of the outline bit, and must refuse with the reason when no good place for them exists. Pins that are still right stay.
- The toolpath engine must make a typed depth that went through the board before go through it after the board changed its thickness.
- The toolpath engine must tell the member what it changed by itself, in the job and before the files are written. When pins moved it must warn not to use pin holes that were drilled before.
- The G-code post must refuse a board's job in which the hole of a pin goes through the board or its copper.

**Rationale.** SRC-16#p26 and SRC-19#p25 describe the one action. One file per side (SRC-16#p26) replaces the file per bit of SRC-21#p14 on machines that can change bits during a job. On a machine whose profile is incomplete, the job can be planned and simulated, but not posted. No machine is marked for boards until the space marks one, so HackCAD asks. As built (#125), the mark is set in Machine setup, and a copy of a machine does not take it over. The operations are made again when the member clicks Update job; until then the job is out of date, can be simulated and looked at, and is not posted. Until a review (#125), an update kept a pin that the larger board had grown over, and a typed depth that no longer went through a thicker board. A pin that is typed into the part of an ordinary job stays allowed (R-CAM-017); a pin in the waste of an opening does not stand in the board.

**Verification.** GoogleTest with both boards and a test profile that is Ready; Qt Test for the link. The handheld's double-sided board goes from one click to two clean setups.
