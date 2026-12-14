**Requirement.** A board on which traces of different nets touch, or break their clearance, would be milled with a fault. The job can be looked at, but not posted.

- The toolpath engine must ask the board model for the board's copper conflicts whenever a job made from a board is posted.
- The G-code post must refuse to post any setup of the job while a conflict exists, naming the two nets and the place of each one.
- The G-code post must refuse to post when the conflicts cannot be worked out, and must not take that as "no conflict".
- The app window must open the board at the conflict when its reason is clicked.

**Rationale.** UF-103 blocks CAM posting until the board is clear (SRC-15#p32). Conflicts are found by the electronics side; CAM only obeys the result and, in doubt, refuses.

**Verification.** GoogleTest with boards that have none, one and two conflicts, and a check that fails; Qt Test for the button. The night light with SDA over 5V cannot be posted until the overlap is fixed.
