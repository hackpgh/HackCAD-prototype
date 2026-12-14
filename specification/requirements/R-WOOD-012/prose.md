**Requirement.** The exploded view pulls the parts apart along the directions in which their joints come apart, and plays them back together one at a time. It starts with the part that has the most joints and adds neighbours in the order the joints were made. The member can drag the list into another order, which is kept in the project. If a part could not be put in because others already block its way, HackCAD says which ones. A slider goes from together to apart; Space plays, a second per step; the arrow keys step. With reduced motion turned on in the system, steps change without movement. None of this moves the parts in the model.

**Rationale.** Members rehearse the glue-up (SRC-15#p6). The rule for the first order and the distances are assumed.

**Verification.** GoogleTest for the order and directions, Qt Test for the controls.
