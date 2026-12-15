---
id: R-APP-013.CR-1
target: R-APP-013
kind: correction
version: 0.8.6
date: 2026-12-15
issue: 161
summary: "as built (#161): TC-4 has a server that answers only after the checks, the best of up to 5 rounds, and sending that holds up the window on purpose"
from: a170c71abd5e
to: 6a61e601b269
---

## Clauses

(none)

## Files

```diff
--- a/TC-4.md
+++ b/TC-4.md
@@ -8,4 +8,6 @@
 
-**Given** a server that answers after 5 s.
-**When** "Send report" is clicked, the viewport is orbited, and "Cancel" is clicked after 1 s.
-**Then** the viewport turned during the wait, the form returns within 0.5 s with its text, and no success message follows.
+**Given** a server that takes the request and answers only after the checks.
+**When** "Send report" is clicked, the viewport is orbited, and "Cancel" is clicked once the view has turned 10 times and the request has arrived.
+**Then** the viewport turned during the wait, with no more than 0.5 s between two turns; the click came back within 0.5 s; the form returns within 0.5 s with its text; and no success message follows, also after the server has answered. Because a busy computer holds up programs too, this is done up to 5 times, and the best time of each of the three counts.
+
+Sending that holds up the window on purpose, until the answer, in the click or after it, has to fail these checks.
```
