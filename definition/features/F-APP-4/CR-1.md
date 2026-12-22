---
id: F-APP-4.CR-1
target: F-APP-4
kind: clarification
version: 0.11.2
date: 2026-12-22
issue: "#320"
summary: "definition audit 10: measurable bars, built behaviour of #55 #57 #61 #64 #67 #71 #115 #136, missing requires (#320)"
from: b1e7423bf31d
to: d05bf1824e9b
---

## Clauses

@ AC1 edit
~ With any tool active, the hint {+bar +}names the next [-action,-]{+action in one sentence followed by the tool's key,+} and it changes [-as-]{+on+} [-soon-]{+the+} [-as-]{+next screen update after+} that action is done (UC-1).
@ AC2 edit
~ A [-fillet-]{+fillet, chamfer or shell+} too large for its edge gives a message with {+what failed, why, how many later steps wait and +}the largest [-radius-]{+size+} that [-works,-]{+builds, found within 1 second,+} and applying that fix repairs the model (UC-2).
@ AC7 insert after AC6
+ An empty project, sketch, model tree and library shelf each say why they are empty and name the first action (UC-1).
@ AC8 insert after AC7
+ A value field with a recommended value shows the one-line reason for it beside the field (UC-1).

## Files

(none)
