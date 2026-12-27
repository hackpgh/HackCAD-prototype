---
id: A-EVAL-1
title: Feature evaluator and cache
status: active
version: 0.21.3
rev: 7
page: ARCH.1
slot: elements
order: 3
level: component
realizes: [F-HIST-1, F-HIST-2, F-HIST-3, F-HIST-4, F-HIST-5, F-FEAT-1, F-FEAT-2, F-FEAT-3, F-FEAT-4, F-FEAT-5, F-FEAT-6, F-FEAT-7, F-FEAT-8, F-FEAT-9, F-FEAT-11, F-FEAT-12, F-SKT-9, F-PRM-4, F-MACH-2, F-MACH-3, F-MACH-4, F-MACH-5]
hash: fe631b089b40
refs: [A-DOC-1, A-FILE-1, A-KERN-1, A-NAME-1, A-PRM-1, A-SOLV-1]
---

P1: provides: `rebuild(snapshot)` — full-quality shapes, names and per-feature status, as a cancellable job
P2: provides: `Previewer` (`eval/preview.h`) — a ghost of what one command would make: only its step is computed, against the shapes before it, as a coarse mesh that is never kept; one job at a time, always the newest; through the C interface as `hc_request_preview` and `hc_take_preview`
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
K6: A step that reads another body later in the plan MUST be built once the step of that body that it names is built, whether or not that body is finished
