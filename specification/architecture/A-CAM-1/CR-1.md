---
id: A-CAM-1.CR-1
target: A-CAM-1
kind: clarification
version: 0.21.4
date: 2026-12-30
issue: 402
summary: "audit (#402): jobs and tool library as built, unbuilt parts marked"
from: b5b63d7004ce
to: 425ac700f647
---

## Clauses

@ P1 edit
~ provides: `toolpath(job, setup, operation)` — moves with feed and spindle speed, as a cancellable [-job-]{+job; not built+}
@ P5 edit
~ provides: height fields — from images, models and [-meshes-]{+meshes; not built+}
@ P6 edit
~ provides: board milling job — isolation per side, one drill operation per hole size, and outline with tabs [-last-]{+last; not built+}
@ P7 insert after P6
+ provides: machining jobs — the commands that add, change and delete jobs, setups and operations, and the views `jobs` and `job_plan`, which work out the blank, the zero, the reach of the machine and the reasons a job is not ready
@ P8 insert after P7
+ provides: the tool library of starter, space and member bits, the view of which bit suits a cut, and the command `renumber_tools`

## Files

(none)
