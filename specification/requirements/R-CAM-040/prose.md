**Requirement.** A depth has one starting place, the top of the blank as it lies on the machine in that setup. It is the same for the number in the panel, the number that a member types, the list of paths and the messages.

- The panel must name the place below the number, and say how deep the cut is in the part when the blank is thicker than the part.
- Typing the number that is shown must change nothing, in millimetres and in inches, although the display rounds.
- The project must keep the depth below the top of the part. A project made before keeps every cut as deep as it was, and a pocket stays as deep in the part when its blank gets thicker.
- A depth that does not reach the part, goes deeper than the hole, or differs from what a screw head or the width of a line asks for must be refused with the reason.

**Rationale.** The top of the blank can be measured before anything is cut, with a caliper or the touch plate, and most setups have their zero there. The top of the part lies inside the wood until the blank is faced. A facing is as deep as what it takes off, which would be 0 or less from the top of the part. In a setup from below, the side that lies up is the top. How deep a bit reaches counts from the blank as well. The part stays the reference for what is kept, because a pocket belongs to the part and not to the board that was bought.

**Verification.** GoogleTest with random parts, blanks, setups, kinds of cut and units, which types each shown number back; Qt Test for the panel.
