---
id: R-HIST-006.CR-3
target: R-HIST-006
kind: editorial
version: 0.19.8
date: 2026-12-19
issue: "#278"
summary: "audit (#278): test cases backfilled for R-FEAT-002 C9, R-HIST-005 C14 C15, R-HIST-006 C11 (tests of #263); A-EVAL-1 as built (Step::after, left_by, preview thread start), A-API-1 hc_wait_rebuild in tests, R-VIEW-002 release attribution"
from: ba670be2cb4e
to: 66c83b0cb26f
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/TC-8.md
@@ -0,0 +1,13 @@
+---
+id: TC-8
+title: A face not found at opening stays where it was
+verifies: [C11]
+---
+
+Framework: GoogleTest (repair.a_face_not_found_at_opening_is_to_check_and_no_change).
+
+**Given** a sketch on a side face of extrude-1, and the same document with its face name changed to a name of another face of the block, and to a name of a block that does not exist.
+
+**When** each document is opened.
+
+**Then** the sketch is listed to check with "What it lies on cannot be found.", its plane is where it was within 1e-9 mm, the document is not unsaved, and there is no step of the history to undo.
```
