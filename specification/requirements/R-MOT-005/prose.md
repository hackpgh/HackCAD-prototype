**Requirement.** A motor is placed under a gear with everything that it needs: the bore for its shaft, a clearance hole, and slots to adjust the mesh.

- The motion engine must place the chosen motor on the side of the host away from the gear, with its shaft on the gear's axis and through the host, and must offer the other side.
- The motion engine must set the gear's bore from the motor's shaft, with its flat where it has one, and the press fit of the printer profile.
- The motion engine must cut a clearance hole for the motor's boss and one slot for each mounting hole, all along the line between the two gears' centres, with 1.5 mm of movement to each side by default.
- The motion engine must add the motor, the bore, the holes and the drive in one undoable step.
- The motion engine must refuse a motor that would hit another part, naming it, or whose shaft does not reach at least half of the gear's width, with the missing length.
- The motion engine must keep the holes on the line between the centres when the gear is moved.

**Rationale.** The motor used to be placed by hand under the pinion (UF-15). Slots let the mesh be adjusted, because printed gears are never perfect (SRC-27#p16). The half width is assumed.

**Verification.** GoogleTest measures the holes' direction and size. Driving the pinion with a NEMA 17 gives four slots of ±1.5 mm that point at the large gear.
