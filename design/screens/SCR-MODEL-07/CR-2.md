---
id: SCR-MODEL-07.CR-2
target: SCR-MODEL-07
kind: correction
version: 0.15.6
date: 2026-12-20
issue: "#41"
summary: "as built (#41): the shell's section is drawn in the panel and the 3D view is left as it was (SCR-MODEL-07 E5, I2, R-FEAT-013 C4, TC-4); a closed hollow ghost needs a selected body (S1); the thinnest place and a face that cannot lean are outlined in red with the core's reason (S2, S3); ribs lie along the longest side (R-FEAT-014 C2)"
pins: [definition@0.10.1]
from: 694a5e965ed6
to: 1d60ccce3d99
---

## Clauses

@ E5 edit
~ Section preview | {+drawing in the panel of the body +}cut [-view-]{+through+} [-that-]{+its+} [-opens-]{+middle,+} [-by-]{+seen+} [-itself-]{+from the front+} | shows the wall, the gap and the liner with their [-sizes.-]{+sizes; the 3D view is not changed.+}
@ S1 edit
~ [-nothing-]{+no face+} picked for Shell:{+ with a body selected+} the ghost is a closed hollow [-body, with-]{+body;+} the hint{+ is+} "Click the faces to leave open".
@ S2 edit
~ wall too thick: red ghost, the {+face of the +}thinnest place [-marked,-]{+outlined in red, and the panel says why, as+} "Wall too thick [-here-]{+here:+} [-·-]{+3 mm on both sides needs 6 mm, where the body is 5 mm across.+} Try 2.4 [-mm".-]{+mm."+}
@ S3 edit
~ draft not possible on a face: that face is {+outlined in +}red,{+ and the panel says+} "This face cannot lean [-this-]{+against+} [-way".-]{+the pull direction: <face>".+}
@ I2 edit
~ closing the panel [-restores-]{+leaves+} the view [-that-]{+as+} [-was-]{+it+} [-there before-]{+was:+} the section [-opened.-]{+is drawn in the panel, not in the view.+}

## Files

(none)
