---
id: R-HIST-005.CR-2
target: R-HIST-005
kind: editorial
version: 0.19.8
date: 2026-12-19
issue: "#278"
summary: "audit (#278): test cases backfilled for R-FEAT-002 C9, R-HIST-005 C14 C15, R-HIST-006 C11 (tests of #263); A-EVAL-1 as built (Step::after, left_by, preview thread start), A-API-1 hc_wait_rebuild in tests, R-VIEW-002 release attribution"
from: 264a23e551cf
to: e561684c17af
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: No fingerprint, no candidates
+verifies: [C14]
+---
+
+Framework: GoogleTest (resolver.is_lost_without_a_fingerprint).
+
+**Given** the plate with a fillet whose pick has no stored fingerprint, as a file that never had a complete rebuild stores it, and the outline of the sketch under it drawn again.
+
+**When** the part is built.
+
+**Then** the name is lost, with no candidates, and the step is failed; with a fingerprint stored, the same change is only likely, with candidates.
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,13 @@
+---
+id: TC-7
+title: A sketch or projected edge waits for a person
+verifies: [C15]
+---
+
+Framework: GoogleTest (repair.a_step_with_its_own_state_does_not_follow_a_likely_match).
+
+**Given** a sketch on a side face of extrude-1 whose reference is renamed so that the match is likely, and, in a second document, a sketch with a projected edge whose source name is renamed the same way.
+
+**When** the block under them is made longer, a part is added, and the model rebuilds.
+
+**Then** the sketch's plane and parameters equal what they were before, within 1e-9 mm, and it is still among the references waiting for a person; the projected edge keeps its form and its old edge, with state likely.
```
