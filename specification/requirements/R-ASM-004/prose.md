**Requirement.** Six joints say how one part may move against another. The solver finds positions that satisfy all joints, or says which ones contradict each other and moves nothing.

- The assembly solver must offer these joints with these free movements: fixed, none; slider, along one line; revolute, around one axis; cylindrical, along and around one axis; planar, two directions in a plane and a turn in it; ball, all turns about a point.
- The assembly solver must satisfy every joint within 0.001 mm and 0.001 degrees.
- The assembly solver must find, for chains and closed loops, the solution nearest to the current position, and must not jump to a mirrored solution.
- The assembly solver must, when no solution exists, leave all parts where they are and name a set of joints that contradict each other of which none can be left out.
- The assembly solver must report joints that repeat what others already fix as "not needed", and must not treat them as an error when they agree.
- The assembly solver must refuse picks that cannot form the joint, and must say which geometry it needs. At least one of the two picks has to be a line, a flat face or a point that suits the type; the other may be a whole part. Two whole parts make only a fixed joint.
- The assembly solver must keep one part of the assembly, and one of every sub-assembly, still: the first one inserted, unless the member chooses another.

**Rationale.** The joints and their descriptions are from SRC-18#p27. Fixed is the name that members see; SRC-15#p17 calls it fastened. A silent jump to a mirrored solution is the most confusing failure of such solvers. The tolerances are assumed. Finding the smallest of all sets would mean trying every combination of joints; a set of which none can be left out says the same to a member, and is found by leaving out one joint after the other.

**Verification.** GoogleTest counts the free movements of each joint, solves closed loops, and tries random drags. Each joint allows exactly its own movements and no others.
