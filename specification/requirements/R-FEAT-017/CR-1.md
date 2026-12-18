---
id: R-FEAT-017.CR-1
target: R-FEAT-017
kind: correction
version: 0.14.3
date: 2026-12-18
issue: "#42"
summary: "as built (#42): the fine-thread warning marks the step and the hole is still made; the tests are named"
from: 2be5472df4dc
to: 8e72ea32bbfe
---

## Clauses

@ C5 edit
~ A-UI-1 MUST warn in amber when the pitch{+ of a Modelled thread+} is less than twice the printer's nozzle width, and suggest a heat-set [-insert.-]{+insert; A-EVAL-1 MUST mark the step with that warning, so that the ghost and the history show it, and still build it.+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -13 +13,3 @@
 **Then** the solid has only the Ø4.2 bore; the thread data read M5 × 0.8, depth 10, right hand.
+
+Test: `hole_test` `thread_shown_only`.
--- a/TC-2.md
+++ b/TC-2.md
@@ -13 +13,3 @@
 **Then** both solids are closed and valid; on a section the crests are 1.25 mm apart (± 0.005) and the flanks have moved by 0.125 mm.
+
+Test: `thread_test` `a_modelled_shaft_and_nut_are_closed_valid_and_measure_right` and `refuses_pitches_and_lengths_beyond_its_limits`; in a hole, `hole_test` `thread_modelled`.
--- a/TC-3.md
+++ b/TC-3.md
@@ -13 +13,3 @@
 **Then** the warning is shown for M3 and not for M8.
+
+Test: `viewport_hole_test` `aFineThreadMayNotPrint`, and in the core `hole_test` `thread_finer_than_the_nozzle`.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** A thread is normally only recorded and drawn as a texture: the model stays light, and drawings and CAM know that the hole is tapped. "Modelled" cuts the real 60° helix, for parts that are printed with their thread, and widens it by the printer's clearance, half on each flank. Modelled threads work for pitches of 0.4 to 4 mm and up to 20 turns (assumed limits). If the pitch is less than twice the nozzle width, HackCAD warns that the thread may not print and suggests a heat-set insert. Both kinds are also available on round shafts.
+**Requirement.** A thread is normally only recorded and drawn as a texture: the model stays light, and drawings and CAM know that the hole is tapped. "Modelled" cuts the real 60° helix, for parts that are printed with their thread, and widens it by the printer's clearance, half on each flank. Modelled threads work for pitches of 0.4 to 4 mm and up to 20 turns (assumed limits). If the pitch is less than twice the nozzle width, HackCAD warns that the thread may not print and suggests a heat-set insert; the hole is still made, and the step shows the warning like any other. Both kinds are also available on round shafts.
 
```
