---
id: R-HIST-001
title: Rebuild from the first changed step, reusing cached results
status: active
version: 0.2.0
rev: 0
page: REQ.HIST
slot: reqs
order: 1
source: [F-HIST-1.AC6, F-HIST-1.AC2, F-HIST-2.AC1]
constrained_by: [A-EVAL-1, A-KERN-1, M-FEAT-1, M-PART-1, ADR-6]
hash: be5d56df8df6
pins: [specification@0.5.0]
---

C1: A-EVAL-1 MUST evaluate the steps of a part in history order, each as a pure function of its input shapes, resolved references and evaluated parameter values, returning a shape and a naming map.
C2: A-EVAL-1 MUST key each result by a hash of at least 128 bits over the step type and its version, the parameter values, the resolved references, the keys of its input shapes and the kernel adapter version.
C3: A-EVAL-1 MUST return the stored result, without calling A-KERN-1, when the key of a step is in the cache.
C4: A-EVAL-1 MUST pass the input shape on unchanged for a suppressed step and for a step whose condition is off.
C5: A-EVAL-1 MUST NOT evaluate steps of a part whose inputs did not change.
C6: A-EVAL-1 MUST give the same naming map, the same face and edge counts and a volume equal within 1e-9 (relative) for every evaluation of the same document on the same platform.
C7: A-EVAL-1 MUST limit the cache to 512 MB by default, dropping the least recently used results first, without changing any result.
C8: A-EVAL-1 MUST rebuild a 50-step part completely in under 1 s on the hardware floor.
V1: An evaluation counter in the test build shows which steps were evaluated and which came from the cache.
<!-- file: TC-1.md -->
---
id: TC-1
title: Only the changed step and later ones are evaluated
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** a part with sketch S1 (40 × 30 mm), Extrude 1 (10 mm), Fillet 2 (2 mm on the four vertical edges) and Shell 3 (1 mm, top open), evaluated once.

**When** the fillet radius is set to 3 mm and the part is evaluated; then it is set back to 2 mm and evaluated again.

**Then** the first evaluation runs Fillet 2 and Shell 3 only. The second runs no step at all, and the result equals the first one.
<!-- file: TC-2.md -->
---
id: TC-2
title: Suppressed steps and other parts
verifies: [C4, C5]
---

GoogleTest.

**Given** the part of TC-1 and a second part B with one extrude, in one document.

**When** Shell 3 is suppressed and the document is evaluated.

**Then** the final shape has the key of Fillet 2, its volume equals the volume after Fillet 2, and no step of B is evaluated.
<!-- file: TC-3.md -->
---
id: TC-3
title: Repeatable with a small cache
verifies: [C6, C7]
---

GoogleTest.

**Given** the 50-step benchmark part.

**When** it is evaluated five times with a 512 MB cache and five times with a 1 MB cache.

**Then** all ten naming maps are identical, face and edge counts are equal, volumes differ by less than 1e-9 relative, and the cache never holds more than its limit after an evaluation.
<!-- file: TC-4.md -->
---
id: TC-4
title: Fifty steps in one second
verifies: [C8]
---

GoogleTest benchmark on the hardware-floor runner.

**Given** the 50-step benchmark part and an empty cache.

**When** it is evaluated 10 times, with the cache emptied before each run.

**Then** the median time is under 1,000 ms.
<!-- file: prose.md -->
**Requirement.** A part is rebuilt by running its steps in order. Each step is a pure function: it gets the shape so far, the faces and edges it refers to, and its parameter values, and returns a new shape together with the names of its faces. It reads nothing else. Each result is stored under a hash (at least 128 bits) of everything that went in: step type and version, values, references, the hashes of its inputs and the version of the kernel adapter. After an edit, only steps with a new hash are evaluated; the rest come from the cache, and other parts are not touched. A suppressed step, or one whose condition is off, hands its input on unchanged. The same document always gives the same names, counts and volume. The cache holds 512 MB by default (assumed) and drops the least recently used results first, which costs time but never changes a result. A part with 50 steps rebuilds completely in under 1 s on the hardware floor (8 GB RAM, integrated GPU).

**Rationale.** Pure steps can be tested alone, cached safely and cancelled at any time (SRC-15#p44, SRC-15#p57). Naming depends on repeatable evaluation. Including the step version and the kernel version in the key prevents a file opened in a newer HackCAD from using results of an older one.

**Verification.** A counter shows which steps ran after an edit; repeated evaluations are compared; the 50-step part is timed by the CI benchmarks.
