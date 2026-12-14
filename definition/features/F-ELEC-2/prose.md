**Problem.** Members can mill a board at the space, but general electronics tools are built for factory boards: their default rules do not match an engraving bit, and they know nothing about the case or the machine.

**Change.** HackCAD offers a small board designer for one- and two-layer boards. Members draw the outline, place real parts and connect them by hand or one net at a time with Route assist. Trace width and clearance come from the bit that will cut the board. Where a single-sided board cannot route a connection, a jumper wire hops over.

The finished board is a 3D part for the case and a milling job for the CNC. A job is one G-code file per board side on a machine that can change tools during a job, and one file per tool on one that cannot. Larger designs are pointed to KiCad.
