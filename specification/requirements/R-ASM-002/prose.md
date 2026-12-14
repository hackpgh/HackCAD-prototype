**Requirement.** A named group of instances and joints behaves as one part where it is placed, and can be placed more than once.

- The assembly solver must create a sub-assembly from selected instances, or an empty one by name, keeping every part where it is in space.
- The assembly solver must keep joints between the members inside the sub-assembly, and must move a sub-assembly as one body in the assembly that holds it unless one of its own joints is marked as movable from outside.
- The assembly solver must allow sub-assemblies inside sub-assemblies, to a depth of at least 8.
- The assembly solver must refuse to place an assembly inside itself, directly or through others, naming the chain.
- The assembly solver must be able to dissolve a sub-assembly, keeping all parts in place and joining them as they were.
- The app window must let a sub-assembly be opened in place with the rest dimmed, and folded in the tree.

**Rationale.** The cast-frame machine is built this way (SRC-22#p16). The depth of 8 is assumed.

**Verification.** GoogleTest covers moving, nesting and loops; Qt Test covers opening in place. The gantry moves along the rails with one slider joint.
