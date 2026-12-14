**Requirement.** Pockets, holes, text and the outline already on the model become operations when the job is created. They stay linked to the model, and run in a safe order.

- The toolpath engine must create one operation for each machining feature that can be reached from the setup's side, taking the shape, the depth and the side from the feature.
- The toolpath engine must order new operations as pin holes, facing, pockets, holes, countersinks, engraving and the outline, with the outline always last in the job.
- The toolpath engine must refuse a manual order that puts the outline before another operation of the same side, or anything before the pin holes.
- The toolpath engine must list the features that can only be reached from the other side, and must not create an operation that cuts through the part to reach them.
- The toolpath engine must follow a changed feature, and must mark an operation as a problem, keeping its settings, when its feature has been deleted.
- The toolpath engine must limit the depth to the stock's thickness, and must end a through cut 0.5 mm below the stock.
- The viewport must draw cutting moves as solid lines and moves above the stock as dotted lines, with only the selected operation at full strength.

**Rationale.** This is the step that "removes the hardest CAM setup work" (SRC-20#p28). An outline cut too early releases the part while it is still being cut. The 0.5 mm overcut is assumed.

**Verification.** GoogleTest uses the router table model and edits it. The router table top gives five operations for setup A without any entry by the member.
