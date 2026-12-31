**Requirement.** Whole parts take the constraints that sketches have. They are solved by the solver of the joints, together with these, so a part can have a joint and constraints at the same time. A part that only constraints hold is one rigid shape on a plane.

- The assembly solver must offer centre on, concentric, distance, align (horizontal or vertical), equal spacing, symmetric, angle and lock position, between parts, or between a part and a face, edge or opening.
- The assembly solver must solve them together with the joints and links, with each part that no joint holds as a rigid body with two shifts and one turn on the chosen plane, within 0.001 mm and 0.001 degrees.
- The assembly solver must keep constraints when their target moves or changes size, and must move the part with it. The part that is picked first moves; the part that stays still never does.
- The assembly solver must refuse a constraint that contradicts others, must leave all parts in place when it refuses one, and must show the sketches' conflict card with the constraints and joints in words and what each choice removes.
- The assembly solver must mark a constraint whose target no longer exists, keep the part where it is, and offer to pick again.
- The assembly solver must accept values, units and parameters for distance, equal spacing and angle.
- The assembly solver must solve 50 parts with 100 constraints within 16 ms on the minimum hardware.

**Rationale.** One language for sketches and parts (SRC-28#p19). SRC-15#p46 proposed the sketch solver for it. As built the joint solver does it (#105): PlaneGCS works in one plane and knows no joints, so two solvers in turn could undo each other's work, and a contradiction between a joint and a constraint could not be named. Automatic layout and Place from case build on this later. The 50 parts and 100 constraints are assumed; the 16 ms is the sketch budget in SRC-15#p57.

**Verification.** GoogleTest covers each constraint with its counts of free movement, contradictions and random drags. A display centred on its opening follows the opening.
