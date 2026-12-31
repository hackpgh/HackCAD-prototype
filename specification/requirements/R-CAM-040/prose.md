**Requirement.** A depth has one starting place, the top of the blank as it lies on the machine in that setup. It is the same for the number in the panel, the number that a member types, the list of paths and the messages.

- The panel must name the place below the number, and say how deep the cut is in the part when the blank is thicker than the part.
- Typing the number that is shown must change nothing, in millimetres and in inches, although the display rounds.
- The project must keep the depth below the top of the part. A project made before keeps every cut as deep as it was, and a pocket stays as deep in the part when its blank gets thicker.
- A depth that does not reach the part, goes deeper than the hole, or differs from what a screw head or the width of a line asks for must be refused with the reason.
- A setup must start from the blank as the setups before it leave it. When facing in setup A takes 3 mm off a blank of 18 mm, setup B counts on 15 mm.
- The program cannot know what was really cut. It must say what it assumes: what has to be cut first and how thick the blank is then.
- It must say when the zero of a setup lay on wood that is gone by then, and when a facing takes the tabs off that hold a part.

**Rationale.** The top of the blank can be measured before anything is cut, with a caliper or the touch plate, and most setups have their zero there. The top of the part lies inside the wood until the blank is faced. A facing is as deep as what it takes off, which would be 0 or less from the top of the part. In a setup from below, the side that lies up is the top. A setup before may have made the blank thinner. Without knowing that, a cut from the other side with its zero on top went deeper than planned by what was faced off, into the table. Only what clears the whole face counts, because only then does the blank lie differently or end elsewhere. A pocket beside standing wood does not change where the blank ends. How deep a bit reaches counts from the blank as well. The part stays the reference for what is kept, because a pocket belongs to the part and not to the board that was bought.

**Verification.** GoogleTest with random parts, blanks, setups, kinds of cut and units, which types each shown number back. A second test sweeps the bit through a model of the blank over all setups, with random parts, blanks, zeros, flips and orders; Qt Test for the panel.
