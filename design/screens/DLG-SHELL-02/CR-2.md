---
id: DLG-SHELL-02.CR-2
target: DLG-SHELL-02
kind: revision
version: 0.4.1
date: 2026-12-14
issue: 5
summary: "as built (#5): one project at a time, no progress bar, and a state for data that cannot be restored"
pins: [definition@0.3.0]
from: 7e235081268d
to: aed2a4ccdd2e
---

## Clauses

@ E1 edit
~ Text "HackCAD closed unexpectedly. Your work on ‹name› was kept" | the recovery data | one [-row per -]project [-that-]{+at+} [-was-]{+a+} [-open-]{+time, the last one changed first; "untitled" when it has no name+}
@ S3 replace
- state restoring: → a progress bar with the step count
+ state restoring: → nothing is shown: 10,000 changes take well under a second
@ S4 insert after S3
+ state cannot restore: neither the saved file nor a recovery copy is there → "‹name› can't be restored. ‹reason›" with "Close"; the recovery data is kept

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-Shown once after a crash. Restore is the primary choice because losing work is the worse mistake. Deciding later loses nothing.
+Shown once after a crash. Restore is the primary choice because losing work is the worse mistake. Deciding later loses nothing. One window holds one project, so after one is opened the others are asked about at the next start. The picture of the model in the mockup is missing in the app until projects have thumbnails.
```
