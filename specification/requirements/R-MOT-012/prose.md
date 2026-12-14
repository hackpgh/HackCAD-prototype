**Requirement.** From the swing that the member wants, HackCAD proposes a rocker. From the finished sketch it makes bars that can be printed and that pass over each other.

- The motion engine must propose, for a wanted swing from 5 to 120 degrees, a rocker length to 0.5 mm with the crank, coupler and ground kept, whose swing is within 1 degree of the wish and whose crank turns fully.
- The motion engine must say so when no such rocker exists, and then propose a crank length by the same rule, or the nearest swing that is possible.
- The motion engine must not change a length until the member accepts the proposal, and must change the parameter on acceptance where the length comes from one.
- The motion engine must make one body for each moving bar, with round ends, the given thickness and width, and pin holes at the pivots sized by the pin and the chosen fit.
- The motion engine must, with Stack in layers on, place the bars on separate layers so that they do not touch in any position of the cycle.
- The motion engine must refuse a width less than the pin hole plus 2.4 mm, giving the least width.
- The motion engine must keep the bars linked to the sketch, and give them the print process.

**Rationale.** The tutorial finds 51 degrees by changing rocker_l to 15 (SRC-24#p18). The bar values are from SRC-24#p15. The 0.5 mm step and the 1.2 mm wall on each side are assumed.

**Verification.** GoogleTest works the swing out again from the proposal and checks the bars over one turn. A wish of 51 degrees proposes a 15 mm rocker, and the toaster's bars are three separate bodies.
