**Requirement.** A link ties the movement of one joint to another by a fixed ratio: turns to turns, or turns to travel.

- The motion engine must offer these links: gear pair (revolute to revolute), belt (revolute to slider, or revolute to revolute), lead screw (revolute to slider or cylindrical) and rack and pinion (revolute to slider).
- The motion engine must keep the linked movements at their ratio within 0.001 mm or 0.001 degrees in both directions, whichever side is moved.
- The motion engine must work out the ratio from teeth for gears, teeth x pitch for belts, pitch x starts for screws, and pi x module x teeth for racks, with the sizes that the parts state until the member types others.
- The motion engine must stop all linked movements when any of them reaches its limit.
- The motion engine must refuse a link that would drive a joint that another link already drives, or that would close a loop with a different ratio, naming the other link.
- The motion engine must let several lead screws be driven together as one movement, and must let a link's direction be reversed.
- The motion engine must work out steps per mm and steps per degree from the motor's steps per turn (200 by default), the microstepping (1/16 by default) and the ratio, shown to 2 decimals.
- The motion engine must keep a link that has lost one of its joints, marked as incomplete, without moving anything by it, and must remove a link of which no joint is left.
- The motion engine must count the turns of a joint on past a full turn, so that a linked part does not jump at 360 degrees.
- The motion engine must leave the parts where they are when the sizes or the direction of a link change.

**Rationale.** The four links are from SRC-15#p17 and SRC-18#p27. The numbers for firmware must come from the same ratio that moves the model. The motor defaults match the tutorials' values of 80, 26.67 and 400.

**Verification.** GoogleTest with values worked out by hand. Turning either screw moves the gantry 8 mm per turn and stops at the slider's limit.
