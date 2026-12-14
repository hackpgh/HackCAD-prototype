**Requirement.** The two gears are real bodies with involute teeth. Their joints and their link are made in the same step, and the mesh can be checked over a full turn.

- The motion engine must make involute spur gears with an outer diameter of module x (teeth + 2) and a root clearance of 0.25 x module, with flanks within 0.01 mm of the true curve.
- The motion engine must thin the teeth by the backlash, shared equally between both gears.
- The motion engine must add both bodies, both revolute joints and the gear link in one undoable step.
- The motion engine must turn the second gear so that its teeth lie in the gaps of the first.
- The motion engine must check the mesh over one full turn of the larger gear in steps of at most 1/20 of a tooth, and report the angle and depth of the first overlap over 0.01 mm, and any position without contact within the backlash + 0.05 mm.
- The motion engine must mark an earlier mesh check as out of date when a gear, its bore or the distance changes.

**Rationale.** Gears had to be made in Model and linked again in Assembly (UF-10, SRC-27#p25). Generators are built-in feature types, not library scripts (SRC-15#p51). The tolerances are assumed.

**Verification.** GoogleTest measures diameters and flanks, runs the check on good pairs, and spoils a pair on purpose. The pan gears turn without a collision in a full turn, and turning the pinion by 45 degrees turns the table by 15.
