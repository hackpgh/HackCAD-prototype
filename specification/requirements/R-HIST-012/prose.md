**Requirement.** Hovering a step for half a second shows its picture enlarged in the lower-right corner of the viewport; the model does not move. V opens Split view: the chosen step on the left with its change in orange, the finished part on the right. Both can be turned, moved, zoomed, cut and measured. Their cameras move together until "Cameras linked" is clicked. While Split view is open, a click on another step changes the left side only and does not roll the history back. The left side cannot be edited; clicking a face there opens the step that made it through the normal editing banner. V, or "Close split (V)", returns to one view. Nothing in this requirement changes the document.

**Rationale.** Comparing needs both states at once, and there must be only one way to change history (SRC-28#p6, SRC-16#p28). The half second matches the hover time of the tool pictures (SRC-16#p8).

**Verification.** Scripts in the app, with the document revision checked before and after.
