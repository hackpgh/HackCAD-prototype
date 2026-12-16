---
id: R-HIST-001.CR-1
target: R-HIST-001
kind: correction
version: 0.10.11
date: 2026-12-16
issue: "#27"
summary: "as built (#27): a worker thread rebuilds only what changed and keeps the last good model"
from: be5d56df8df6
to: b63897e910c8
---

## Clauses

@ C1 edit
~ A-EVAL-1 MUST evaluate the steps of a [-part-]{+body+} in history order, each as a pure function of its input shapes, resolved references and evaluated parameter values, returning a shape and a naming map.
@ C2 edit
~ A-EVAL-1 MUST key each result by a hash of at least 128 bits over the step type and its version, the parameter values, the resolved references, the keys of its input [-shapes and-]{+shapes,+} the kernel adapter [-version.-]{+version and the version of the kernel.+}
@ C5 edit
~ A-EVAL-1 MUST NOT evaluate steps of a [-part-]{+body+} whose inputs did not change.
@ C7 edit
~ A-EVAL-1 MUST limit the [-cache-]{+cache, which all projects of the app share,+} to 512 MB by default, dropping the least recently used results first, without changing any result.
@ C9 insert after C8
+ A-EVAL-1 MUST store a failure under the key of its step like any other result.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -3,10 +3,10 @@
 title: Only the changed step and later ones are evaluated
-verifies: [C1, C2, C3]
+verifies: [C1, C3]
 ---
 
-GoogleTest.
+GoogleTest `eval.computes_only_the_changed_step_and_those_after_it`. Fillet and shell are steps of the test, which do with booleans what is needed, until the real ones exist.
 
-**Given** a part with sketch S1 (40 × 30 mm), Extrude 1 (10 mm), Fillet 2 (2 mm on the four vertical edges) and Shell 3 (1 mm, top open), evaluated once.
+**Given** a body with Extrude 1 (a block of 40 × 30 × 10 mm), Fillet 2 (2 mm) and Shell 3 (1 mm), evaluated once.
 
-**When** the fillet radius is set to 3 mm and the part is evaluated; then it is set back to 2 mm and evaluated again.
+**When** the value of Fillet 2 is set to 3 mm and the body is evaluated; then it is set back to 2 mm and evaluated again.
 
--- a/TC-2.md
+++ b/TC-2.md
@@ -2,3 +2,3 @@
 id: TC-2
-title: Suppressed steps and other parts
+title: Suppressed steps and other bodies
 verifies: [C4, C5]
@@ -6,7 +6,7 @@
 
-GoogleTest.
+GoogleTest `eval.a_suppressed_step_passes_on_what_it_gets`.
 
-**Given** the part of TC-1 and a second part B with one extrude, in one document.
+**Given** the body of TC-1 and a body of a second part B with one extrude, in one plan.
 
-**When** Shell 3 is suppressed and the document is evaluated.
+**When** Shell 3 is suppressed and the plan is evaluated.
 
--- a/TC-3.md
+++ b/TC-3.md
@@ -6,3 +6,3 @@
 
-GoogleTest.
+GoogleTest `eval.gives_the_same_with_a_small_cache`; `eval.the_order_of_rebuilds_does_not_matter` compares rebuilds in different orders.
 
--- a/TC-4.md
+++ b/TC-4.md
@@ -2,12 +2,12 @@
 id: TC-4
-title: Fifty steps in one second
-verifies: [C8]
+title: Fifty steps
+verifies: [C3, C8]
 ---
 
-GoogleTest benchmark on the hardware-floor runner.
+GoogleTest benchmark `rebuild_benchmark.of_a_part_of_50_steps`, on every runner.
 
-**Given** the 50-step benchmark part and an empty cache.
+**Given** a body of 50 steps, each of which joins a block to it.
 
-**When** it is evaluated 10 times, with the cache emptied before each run.
+**When** it is evaluated 10 times with the cache emptied before each run, then after a change of the first step, then after a change of the last one.
 
-**Then** the median time is under 1,000 ms.
+**Then** 50, 50 and 1 steps are computed. The median times are printed and given to the CI benchmarks, which compare them with earlier ones of the same runner. C8 itself is judged only on a runner of the hardware floor, with a limit of 1,000 ms.
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: What the key covers
+verifies: [C2, C9]
+---
+
+GoogleTest `eval_key.is_sha_256`, `eval_key.covers_what_a_step_depends_on` and `eval.failures_are_kept`.
+
+**Given** a step with values, references, a body and another body that it uses.
+
+**When** its type, the version of its type, a value, a reference, the ID its faces are named after or the key of an input changes, one at a time; and when only its name changes.
+
+**Then** every change but that of the name gives another key. A step that failed is not computed again while its key is the same.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** A part is rebuilt by running its steps in order. Each step is a pure function: it gets the shape so far, the faces and edges it refers to, and its parameter values, and returns a new shape together with the names of its faces. It reads nothing else. Each result is stored under a hash (at least 128 bits) of everything that went in: step type and version, values, references, the hashes of its inputs and the version of the kernel adapter. After an edit, only steps with a new hash are evaluated; the rest come from the cache, and other parts are not touched. A suppressed step, or one whose condition is off, hands its input on unchanged. The same document always gives the same names, counts and volume. The cache holds 512 MB by default (assumed) and drops the least recently used results first, which costs time but never changes a result. A part with 50 steps rebuilds completely in under 1 s on the hardware floor (8 GB RAM, integrated GPU).
+**Requirement.** A part is rebuilt by running the steps of each of its bodies in order. Until features can change a body, every extrude is a body of its own. Each step is a pure function: it gets the shape so far, the faces and edges it refers to, and its parameter values, and returns a new shape together with the names of its faces. It reads nothing else. Each result is stored under a hash (at least 128 bits) of everything that went in: step type and version, values, references, the hashes of its inputs and the versions of the kernel adapter and of the kernel. Values are in mm and degrees, so changing the units shown changes no hash; the name of a step is not part of it either. After an edit, only steps with a new hash are evaluated; the rest come from the cache, and other bodies are not touched. A failure is kept like a shape, so a step that cannot work is not tried again and again. A suppressed step, or one whose condition is off, hands its input on unchanged. The same document always gives the same names, counts and volume. One cache serves all projects of the app. It holds 512 MB by default (assumed; triangles are counted exactly, shapes are estimated) and drops the least recently used results first, which costs time but never changes a result. A part with 50 steps rebuilds completely in under 1 s on the hardware floor (8 GB RAM, integrated GPU).
 
@@ -4,2 +4,2 @@
 
-**Verification.** A counter shows which steps ran after an edit; repeated evaluations are compared; the 50-step part is timed by the CI benchmarks.
+**Verification.** A counter shows which steps ran after an edit; repeated evaluations are compared; the 50-step part is timed by the CI benchmarks against their own earlier times. Whether it takes under 1 s on the hardware floor is not measured: no such runner exists. On a fast Mac, 50 joins to one growing body take about 0.76 s, a change in the last step 0.04 s.
```
