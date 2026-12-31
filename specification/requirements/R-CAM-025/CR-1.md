---
id: R-CAM-025.CR-1
target: R-CAM-025
kind: correction
version: pending
date: 2026-12-31
issue: "#96"
summary: "as built (#96): the whole job is posted from the moves that were simulated, further reasons to refuse, two kinds of controller with only commands they know, a tap only with a reversing spindle, and what is not confirmed about a stop"
from: 2d92ecd21ab6
to: 91c258042701
---

## Clauses

@ C10 insert after C9
+ A-PROF-1 MUST refuse a template that holds !, ~ or ? anywhere, also in a comment.
@ C11 insert after C10
+ A-PROF-1 MUST refuse a template with a command that neither the maker of its controller names nor the profile lists as known.
@ C12 insert after C11
+ A-PROF-1 MUST refuse a block other than the bit change and the probe that moves the machine or its zero away from the job.
@ C13 insert after C12
+ A-CAM-3 MUST turn !, ~ and ? in every text from the member into plain characters before writing them into a comment.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -9,2 +9,4 @@
 - The G-code post must keep every line at 70 characters or less.
+- The profile store must refuse a template that holds `!`, `~` or `?` anywhere, also in a comment; with a command that neither the maker of its controller names nor the profile lists as known; or with a block other than the bit change and the probe that moves the machine or its zero away from the job.
+- The G-code post must turn `!`, `~` and `?` in every text from the member into plain characters before writing them into a comment.
 
@@ -12,2 +14,4 @@
 
+**As built.** Two kinds of controller are known: a generic one, with the commands of the generic template only, and Grbl 1.1, with the commands that its makers list. Grbl takes lines of up to 80 characters, does not know M6, G43 or canned cycles, and obeys `!`, `~` and `?` at once wherever they stand, also in a comment (github.com/gnea/grbl, documentation and source of version 1.1, checked 2026-12-31). A profile can name further commands that its controller or sending program takes. A template with a fault is named with its block and line; an unknown block is named without a line.
+
 **Verification.** GoogleTest covers valid and invalid templates, the summary's contents and hostile names. A machinist can tell from the first lines of a file which side, bits and zero it needs.
```
