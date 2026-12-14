**Requirement.** A flat bit first removes most of the material and leaves a thin layer. A ball-shaped bit then follows the surface.

- The toolpath engine must create a roughing operation with a flat bit that leaves 0.5 mm by default, and a finishing operation with a ball or tapered ball nose.
- The toolpath engine must rough in layers no deeper than the depth per pass, and must not cut below the surface plus the layer to be left.
- The toolpath engine must place the finishing bit so that no part of it cuts more than 0.02 mm below the surface.
- The toolpath engine must default the finishing stepover to 10% of the bit's diameter, accept 2% to 50%, and show the height of the ridges that it leaves.
- The toolpath engine must refuse a finishing operation without roughing when the finishing bit would cut deeper than its cutting length or twice its diameter in one pass.
- The toolpath engine must use a library for the 3D cutter positions only after it has been evaluated and recorded under ADR-5, and must keep that library behind an interface of its own.

**Rationale.** Two stages are standard for wood reliefs (SRC-15#p55). OpenCAMLib is the proposed library (SRC-15#p43); it has to be evaluated first. The defaults are assumed.

**Verification.** GoogleTest compares the cut with the surface. The simulated relief is within 0.02 mm of the surface wherever the bit can reach, apart from the ridges shown.
