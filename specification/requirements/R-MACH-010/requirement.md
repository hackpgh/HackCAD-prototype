---
id: R-MACH-010
title: Draft check and draft
status: active
version: 0.2.0
rev: 0
page: REQ.MACH
slot: reqs
order: 10
source: [F-MACH-5.C3, F-MACH-5.AC3]
constrained_by: [A-EVAL-1, A-KERN-1, A-REND-1, A-UI-1]
design: [SCR-MACH-05.E3, SCR-MACH-05.E4, SCR-MACH-05.A1]
requires: [R-MACH-007]
hash: 3b6b4295809e
pins: [specification@0.19.16]
---

C1: A-EVAL-1 MUST measure for every pattern face the smallest angle between the face and the pull direction, positive when the pattern releases.
C2: A-EVAL-1 MUST rate a face green from 1°, amber from 0.1° up to 1°, and red below 0.1° or when it is undercut; faces square to the pull are green.
C3: A-EVAL-1 MUST add draft of a given angle, 2° by default, to all red faces, tapering away from the parting plane, so that each face keeps its size at its end nearest the parting plane.
C4: A-EVAL-1 MUST leave a face that cannot take the draft red, and give its reason, without failing the others.
C5: A-EVAL-1 MUST accept draft from 0.5° to 10°.
C6: A-REND-1 MUST draw the three ratings in green, amber and red, each with its own hatching.
C7: A-UI-1 MUST explain a colour on hover, "Comes out cleanly", "Might drag" or "Will tear the sand", with the lifting animation, or two still pictures when reduced motion is on.
V1: Faces of known angle are rated correctly, 2° clears all red ones on the side plate, and undercuts stay red.
