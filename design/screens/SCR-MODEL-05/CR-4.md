---
id: SCR-MODEL-05.CR-4
target: SCR-MODEL-05
kind: correction
version: pending
date: 2026-12-18
issue: "#31"
summary: "as built (#31): the arrow with its floating value, the ghost and the operation that follows the drag are built (E6, E8, E9, S2, S4, I3); a step that cannot be built turns the ghost red and Enter does nothing (S3, S6)"
pins: [definition@0.5.1]
from: ce0c920e300d
to: 5ba45a8b2023
---

## Clauses

@ E6 edit
~ Operation | New body, Join, Cut, Intersect, in a drop-down | {+on a sketch that lies on a face of a body, +}preselected from the [-drag-]{+side+} [-direction-]{+the+} [-and-]{+extrude+} [-shown-]{+goes+} [-by-]{+to (Join out of the body, Cut into it) until one is chosen in the list; a cut shows+} its icon on the value.
@ E8 replace
- Arrow and floating value | on the region in the viewport | drag, or type to replace the value; not built yet: the distance is typed in the panel.
+ Arrow and floating value | a small arrow at the middle of the picked regions, along the normal of their sketch, with the distance in a small box beside its tip | drag the arrow, or type to replace the value; none on picked faces, and an arrow seen end on cannot be grabbed, so a click there picks.
@ E9 edit
~ Ghost |[- dashed-] translucent blue [-shape-]{+faces+} [-of-]{+with dashed edges:+} the [-result-]{+faces the step makes, and those it takes away whole+} | follows every [-input;-]{+input+} [-not built yet:-]{+from+} the [-step-]{+first+} [-shows-]{+valid+} [-in-]{+one;+} [-the-]{+also+} [-view-]{+shown+} [-once-]{+by+} [-it-]{+Revolve,+} [-is-]{+Sweep+} [-added.-]{+and Loft.+}
@ S2 edit
~ cut: the ghost is the removed volume and the value has a cut [-icon;-]{+icon+} [-not-]{+(a+} [-built-]{+red+} [-yet,-]{+disc+} [-as-]{+with+} [-E9.-]{+a white minus).+}
@ S3 edit
~ cannot be built: the [-step-]{+ghost+} [-is-]{+turns+} [-taken-]{+red,+} [-back-]{+keeping+} [-after-]{+the+} [-its-]{+shape+} [-rebuild,-]{+of+} [-and-]{+the last one that could be built,+} the reason with what to do stands under the distance, for example "The sides meet before the end. Make the taper smaller, or the distance [-shorter.";-]{+shorter.",+} [-no-]{+and+} [-red-]{+Enter+} [-ghost.-]{+does nothing; a step added before its ghost was ready is taken back after its rebuild with the same reason.+}
@ S4 edit
~ ghost pending: the last ghost stays until the next is [-ready; not built yet, as E9.-]{+ready.+}
@ S6 edit
~ cut without contact: [-the-]{+as+} [-step is taken back and-]{+S3,+} the panel says "Nothing to cut here." and "Turn the direction round, or move it onto the body."; a minus in the distance turns the direction round, there is no button for it.
@ I3 edit
~ dragging into the body switches Join to Cut; dragging out switches back; an operation picked by hand is not changed by [-dragging;-]{+dragging.+} [-not-]{+A+} [-built-]{+drag+} [-yet,-]{+moves in steps that fit+} the [-operation-]{+zoom+} [-is-]{+(0.1,+} [-chosen-]{+0.5, 1 or 5 mm; 1/32, 1/16, 1/8 or 1/4 in) and puts the focus+} in the [-drop-down.-]{+distance, so typing replaces the dragged value.+}

## Files

(none)
