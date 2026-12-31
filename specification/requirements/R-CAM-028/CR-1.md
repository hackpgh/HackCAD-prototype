---
id: R-CAM-028.CR-1
target: R-CAM-028
kind: correction
version: pending
date: 2026-12-31
issue: "#96"
summary: "as built (#96): the whole job is posted from the moves that were simulated, further reasons to refuse, two kinds of controller with only commands they know, a tap only with a reversing spindle, and what is not confirmed about a stop"
from: 65843ad3d512
to: 1fd704f4b296
---

## Clauses

(none)

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -6,3 +6,3 @@
 
-**Runner.** GoogleTest (core)
+**Runner.** Qt Test (shell)
 
--- a/TC-2.md
+++ b/TC-2.md
@@ -6,3 +6,3 @@
 
-**Runner.** GoogleTest (core)
+**Runner.** Qt Test (shell)
 
--- a/TC-3.md
+++ b/TC-3.md
@@ -6,3 +6,3 @@
 
-**Runner.** GoogleTest (core)
+**Runner.** Qt Test (shell)
 
--- a/prose.md
+++ b/prose.md
@@ -11,2 +11,4 @@
 
+**As built.** The sheet is drawn by the app window from the answer of the G-code post, and its preview is the page that is printed. The pictures become smaller before a second page is begun. The sheet names the files that were saved last; before that it says that they are not saved yet. That the pins need the most room below the zero is checked in the core.
+
 **Verification.** GoogleTest reads the generated PDF's text. A manual test has another member follow the sheet. Someone who has not seen the screen can run both sides from the sheet.
```
