---
id: A-EVAL-1
title: Feature evaluator and cache
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 3
level: component
realizes: [F-HIST-1, F-HIST-2, F-HIST-3, F-HIST-4, F-HIST-5, F-FEAT-1, F-FEAT-2, F-FEAT-3, F-FEAT-4, F-FEAT-5, F-FEAT-6, F-FEAT-7, F-FEAT-8, F-FEAT-9, F-FEAT-11, F-FEAT-12, F-SKT-9, F-PRM-4, F-MACH-2, F-MACH-3, F-MACH-4, F-MACH-5]
hash: 8f0073feb2cb
---

P1: provides: `rebuild(snapshot)` — full-quality shapes, names and per-feature status, as a cancellable job
P2: provides: `preview(snapshot, feature, params)` — a coarse mesh of one edited feature against cached parents
P3: provides: feature-type registry — type name, parameter schema, and the pure `evaluate` function
P4: provides: `result(feature, revision)` — the cached shape, mesh, input hash and status after any history step
P5: provides: feature report — ok, warning or failed, with a reason in plain words and the references that were lost or guessed
U1: uses A-DOC-1 — reads the document snapshot and registers feature commands
U2: uses A-KERN-1 — every shape operation and tessellation
U3: uses A-NAME-1 — names new faces and edges and resolves references
U4: uses A-SOLV-1 — solved sketches as input to features
U5: uses A-PRM-1 — parameter values and yes/no conditions
U6: uses A-FILE-1 — optional shape cache stored in the project file
K1: A feature function MUST NOT read or write anything except its inputs and parameters
K2: The cache key MUST be a hash of the feature type, its version, its inputs and its parameter values
K3: A newer job for the same document MUST cancel an older unfinished one, and a cancelled job MUST NOT publish results
K4: A kernel error MUST be caught per feature and reported on that feature; it MUST NOT end the rebuild job or the app
K5: Preview of a typical edit SHOULD finish in under 100 ms, and a full rebuild of a 50-feature part in under 1 s
<!-- file: prose.md -->
Turns the feature list into shapes. Each feature type is a pure function `evaluate(inputs, params) -> {shape, naming}`; the evaluator walks the graph from the first changed feature and reuses any result whose input hash it has seen (SRC-15#p44). Because the functions are pure, each feature is tested on its own with golden volumes, areas and face counts (SRC-15#p58).

There are two kinds of job. A preview job evaluates only the feature being edited against its cached parents and returns a coarse mesh, so a drag stays live. A commit triggers a full-quality rebuild. Both run on worker threads, and a newer job cancels an older one (SRC-15#p42, SRC-15#p45). A failure is caught on the feature that failed and reported there; the features before it keep their result (SRC-15#p57).

The built-in feature types live here: sketch-based solids, fillets, holes, patterns, fits, decoration, print features and casting states. Other modules register more types through the same interface. The cached result of every step also feeds the History bar pictures and the "final result while sketching" view.
