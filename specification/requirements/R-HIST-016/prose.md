**Requirement.** When a sketch is opened that later steps use, the finished part stays on screen. A switch in the banner changes between Result, which is the default each time, and At this step, which shows the part just before the sketch was used. During a drag the sketch follows the pointer at full speed. The solid is rebuilt in the background 150 ms after the pointer stops, and at once when a value is typed or the drag ends. Until the new solid is ready, or if a later step can no longer be built, the last good one stays. The old outline of the faces that changed is drawn dashed until the sketch is finished, so that before and after can be compared.

**Rationale.** Members expect to see what their change does (SRC-28#p7). Separating the sketch from the solid keeps the drag smooth on any part.

**Verification.** A recorded drag in the app, with the number of rebuilds and the frame times.
