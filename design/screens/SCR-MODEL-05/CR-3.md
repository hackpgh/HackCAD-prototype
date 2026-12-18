---
id: SCR-MODEL-05.CR-3
target: SCR-MODEL-05
kind: correction
version: 0.10.9
date: 2026-12-18
issue: "#232"
summary: "design audit (#232): as built — SCR-MODEL-01 E7 label place and I4 Shift+click; SCR-MODEL-05 not-built parts and failure texts; DLG-SKETCH-04 features and entry; DLG-MODEL-01 repair landed"
pins: [definition@0.5.1]
from: bcb34c43e9e0
to: ce0c920e300d
---

## Clauses

@ E7 edit
~ Socket | section with "Part it holds", Depth and Fit | empty by [-default.-]{+default; not built yet, the panel has no Socket section.+}
@ E8 edit
~ Arrow and floating value | on the region in the viewport | drag, or type to replace the [-value.-]{+value; not built yet: the distance is typed in the panel.+}
@ E9 edit
~ Ghost | dashed translucent blue shape of the result | follows every [-input.-]{+input; not built yet: the step shows in the view once it is added.+}
@ S2 edit
~ cut: the ghost is the removed volume and the value has a cut [-icon.-]{+icon; not built yet, as E9.+}
@ S3 edit
~ cannot be built: [-red-]{+the+} [-ghost,-]{+step is taken back after its rebuild,+} and the reason {+with what to do stands +}under the [-field,-]{+distance,+} for example [-"Taper too steep: the-]{+"The+} sides meet before [-26-]{+the+} [-mm".-]{+end. Make the taper smaller, or the distance shorter."; no red ghost.+}
@ S4 edit
~ ghost pending: the last ghost stays until the next is [-ready.-]{+ready; not built yet, as E9.+}
@ S6 replace
- cut without contact: "Nothing to cut here · Turn the direction round".
+ cut without contact: the step is taken back and the panel says "Nothing to cut here." and "Turn the direction round, or move it onto the body."; a minus in the distance turns the direction round, there is no button for it.
@ I3 edit
~ dragging into the body switches Join to Cut; dragging out switches back; an operation picked by hand is not changed by [-dragging.-]{+dragging; not built yet, the operation is chosen in the drop-down.+}

## Files

(none)
