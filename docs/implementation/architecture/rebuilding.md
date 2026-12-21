---
title: Rebuilding the model
---

# Rebuilding the model

How a change of the document becomes new shapes on the screen while the window goes on. It realizes A-EVAL-1 and implements
R-HIST-001, R-HIST-002, R-HIST-003 and R-TYPE-004.C7. What the geometry itself does is on [Kernel adapter](kernel.md), how faces are found again on [Names of faces and edges](naming.md), how commands are kept on
[Document store and C interface](document.md).

```mermaid
sequenceDiagram
  participant W as Window (thread of the interface)
  participant C as C interface (the same thread)
  participant T as Thread of the core
  W->>C: hc_execute, hc_undo, hc_open
  C->>T: request(plan, revision)
  C-->>W: at once
  T-->>W: hc_wake: there is news
  W->>C: hc_poll_events
  C-->>W: rebuild_started, rebuild_step ...
  T-->>W: hc_wake
  W->>C: hc_poll_events
  Note over C: takes the results over
  C-->>W: rebuild_ended with the bodies that changed
  W->>C: hc_fetch_mesh, hc_query("rebuild")
```

## Who owns what

| State | Owner | Who else sees it |
|---|---|---|
| The document, undo, files | The thread that calls the C interface, one per `hc_context`. In the app that is the thread of the window | The thread of the core never sees the document. It gets a *plan*: a copy of the steps with every formula worked out, which nobody changes |
| The job that runs, waits or has ended | `eval::Worker`, behind its lock | Only through its functions |
| The results on the screen: shapes, meshes, how each step stands | `Worker::shown()`, which only the caller's thread reads and replaces | The last results also go to the next job, unchangeable, as the last good shapes |
| The cache | `eval::shared_cache()`, one for the app, behind its own lock | Any thread. What is in it never changes; a result lives on while someone uses it, also after the cache dropped it |
| The marks, the banner and the progress line | `RebuildMode` in the window | Everything it shows is read from the view `rebuild`; it keeps no knowledge of its own |

## How a result reaches the window

1. Every command, undo, redo and opened project ends in `request()`. It makes the plan and returns. A plan equal to the last one starts no job, so drawing
   in a sketch that no body uses rebuilds nothing.
2. The thread computes step by step and calls `hc_wake` for news. The window answers with one queued call of `hc_poll_events`; several wakes before that
   become one.
3. Only `hc_poll_events` and `hc_wait_rebuild` take the results over, all bodies at once. Between two such calls shapes, meshes, measures and the numbers of
   faces stay as they are, whatever the thread has finished.
4. `Project::bodiesChanged` tells the view, the tree and the banner. The mesh for the screen is made on the thread of the core, so the window only copies it.

## How a newer job ends an older one

`request()` marks the running job as stopped, drops the one that waits and any result that nobody took, and reports each as cancelled. The thread looks at the
mark before each step and each mesh. **Open CASCADE cannot be interrupted:** an outdated job may run on until its current step is done, however long that
is, and the newer job starts only then. Its result is dropped; the steps it finished stay in the cache, so nothing is lost when the member goes
back. A report or result of a job that is no longer the running one is thrown away under the lock, so the order in which things end does not matter.

Opening or closing a project cancels without waiting. Only `hc_destroy`, when the app ends, waits for the thread, so at most for one step. One thread serves one context: a
slow step of a project that was closed also delays the first rebuild of the next one.

## Who may wait

| Who | What happens during a rebuild |
|---|---|
| Edits, undo, redo, save, open, close, most views | Go on. A save writes the document, which is complete at every moment, and never a result |
| Commands that name a face or an edge: a sketch on a face, `project_edges`, `relink_edge` | Wait at most 100 ms, then `HC_BUSY` with "The model is still being rebuilt. Try again when that is done.". The same when the body was replaced since the caller last took results over, because its faces may have other numbers |
| The views `sketch_face` and `sketch_projection` | `HC_BUSY` at once: they are asked while the pointer moves. The window tries again when the rebuild has ended |
| The views `sketch_face`, `sketch_projection`, `repair` and `measure` while a rebuild waits | `HC_BUSY` too. A move of a drag in a sketch runs with `hc_execute_later`, whose rebuild waits for `hc_request_rebuild`, the next change of the document or `hc_wait_rebuild` (#35, [The history of a part](history.md#the-finished-part-while-sketching)) |
| Scripts, the command line, tests | `hc_wait_rebuild(context, ms)` waits for the newest job and takes it over; in the window's tests `Project::waitForRebuild` |

The core tests that name a face of a block wait for the rebuild first with `hc_wait_rebuild` (`sketch_views.give_the_plane_and_the_offers`, `hole.thread_shown_only`, `projection.another_part_and_the_view`, #270), or they would get `HC_BUSY`.

No test sleeps. `evals::Gate` holds a step until the test opens it, and `set_probe` counts the steps that are really computed.

## Steps, keys and the cache

`plan_of()` turns the document into bodies and their steps. A New body extrude starts a body; an extrude that joins, cuts or intersects and a push-pull are further steps of
the body they work on (#29). `registry()` names the types of steps; each `StepType` is a pure
function with a version, the settings of its feature that are lengths (`sizes`, of which `either_way` may be below 0), what else it takes from its feature (`read`: regions,
faces, the body it goes onto and the bodies it `uses`) and where its step goes in the plan (`place`). A feature makes a step when its type is in the
registry: `plan_of()` works out each of those lengths from its formula into the step's values in mm (when several cannot be, the step tells of the first) and hands the step to
`place`; `own_body()` makes it a body of its own, `onto_body()` a step after those of the body it names, and the extrude's own place picks one of the two by its operation. The
keys of the bodies a step uses are part of its key, so a cut is computed again when the tool body changes. A step built from a sketch on a face finds that face on the body as the
last step before the sketch left it (`Step::after`, `references["sketchAfter"]`): the run keeps every built step's shape and key for that, across bodies (the run's `after_`, which also gives a pattern the steps it repeats on its own body; a shape's step gets them by step ID in `Inputs::left` and reads one with `solid_of()` in `src/core/eval/model_steps.h`, naming the step), so a second extrude of the
same sketch lies where the first one does even when the first changed the face, and the key of that shape is part of the step's key (R-SKT-006 C1, #276). `params::size_of()` reads the same `sizes`, so a parameter or an edit in place can give each of them, and
the extrude's commands take formulas for them (#224). To add a type, write the function and register it with its sizes and its place; neither `plan.cpp` nor `sizes.cpp`
names a type. `eval_plan.every_type_states_its_sizes_and_where_its_step_goes` fails by the type's name when an entry has no `place`, or when its function reads a setting
that `sizes` leaves out. It returns a `Solid`: the shape and [the names of its faces](naming.md#what-a-new-type-of-step-supplies).

The key of a step is a SHA-256 hash of: its type and the version of its code, the versions of the kernel adapter and of Open CASCADE, its ID (faces are named after it), all
values in mm and degrees with every bit, its references, the parts that these find in the body, the key of what the steps before it made, and the keys of the other bodies it uses. Parameters are in it as their
values and units as mm, so changing the units shown computes nothing. What people call things is not in it. **Raise the version of a type when the same inputs give another
result.**

The cache holds shapes, meshes and failures up to 512 MB and drops what was not used for the longest time. The bytes of meshes are exact, those of shapes an estimate from
their faces and edges, as Open CASCADE does not tell them. What is on the screen is held by `shown()` as well, so an undersized cache costs time and never a shape. A failure for want of
memory is not kept.

## When a step fails

A step is built, to check, failed, not built (it waits for a failed one, or for a step that is off by its [condition](conditions.md), which is no error) or suppressed (by hand, or by its condition). Every exception of Open CASCADE and of HackCAD's own code, and every shape that is empty or not
closed, becomes a `Failure`. So does a step that [cannot find](naming.md#finding-a-part-again) a face or edge it works on; a step that found only a likely one is built and is to check. Joining, cutting and intersecting are tried again with 0.00001 and 0.0001 mm first. Then:

- later steps of the same body wait, all other bodies go on, also those of the same part;
- the body keeps the last shape that was built to the end, and so does every body that uses it; both are marked as not up to date with the name of the step that failed;
- the document stays as the member made it;
- the window shows a strip above the 3D view: "Showing the last good model · Extrude 1 needs attention", the reason, and what to do. The tree and the timeline mark the step. Fix… opens the [card](naming.md#repairing) with what is missing. Sketches that lost their face or an edge are marked too, and the status bar counts them.

**Not contained:** a wild pointer, a full stack or a signal inside Open CASCADE ends the app, as it did before. The work is then offered from the
[recovery copy](files.md). A thread on macOS has a stack of 512 KB, against 8 MB of the main thread, so deep recursion fails there sooner. A step that never ends cannot be stopped either: the
window stays usable and can save, but no further shape appears, and ending the app waits for it.

## Files

| File | What it does |
|---|---|
| `src/core/eval/key.h` | `Hasher` and SHA-256 |
| `src/core/eval/cache.h` | `Solid`, `Kept` and the `Cache` |
| `src/core/eval/steps.h` | `Step`, the registry of types (`StepType`: version, function, `sizes`, `place`, `read`, `either_way`), `run()`, which contains exceptions, and the probe for tests |
| `src/core/eval/model_steps.*`, `model_reads.cpp` | The functions, places and reads of the two types of the Model tab, `extrude` (version 3) and `push_pull` (version 1); `model_reads.cpp` also has the readers the shapes share with them (`drawing_of()`, `take_plane_as()`, `take_drawing_regions()`, `take_body()`, `numbers()`), and `cut_by()`, the cut of a tool from a body with the names of both, which holes and the idler's slot use (#248); `moved_by()`, the vector helpers `dot()`, `times()`, `plus()`, `minus()`, `join_into()` and `default_gap()`, which lips, splits, mirrors, patterns, edge profiles, shapes and fits share (#293) |
| `src/core/eval/plan.h` | From a document to bodies and steps |
| `src/core/eval/evaluator.h` | `evaluate()`: states, last good shapes, meshes, and `advice()` |
| `src/core/eval/worker.h` | The thread, the jobs and their events |
| `src/core/eval/next_job.h` | `next_job()`: how the threads of `Worker` and `Previewer` wait for the next job or for closing, and make it the running one (#248) |
| `src/core/eval/views.h` | The events and the view `rebuild` as JSON |
| `src/core/kernel/retry.h` | `with_tolerances()` |
| `src/shell/rebuild_mode.h` | `RebuildMode`, `LastGoodBanner` (SCR-MODEL-01.E5), and `RebuildLine`, the line at the lower edge of the toolbar, which comes after 300 ms |
| `src/shell/rebuild_state.h` | Reads the view `rebuild`; the marks and their icons, also for the tree and the timeline |

## Tests and times

| Test | What it checks |
|---|---|
| `tests/core/eval_test.cpp`, `eval_cache_test.cpp` | R-HIST-001, R-HIST-003: which steps are computed, keys, the limit of the cache, failures, retries |
| `tests/core/eval_worker_test.cpp` | R-HIST-002: 50 quick edits, events, dropped results, refusals, closing during a step |
| `tests/shell/rebuild_test.cpp` | The window during a held rebuild: clicks, saving, another project, closing; banner, marks, progress line |
| `tests/shell/viewport_rebuild_test.cpp` | The old model stays in the picture until the new one, and after a failure |
| `tests/benchmarks/rebuild_benchmark_test.cpp` | 50 steps that each join a block to one body. It checks how many steps are computed and gives the times to the [comparison of times](ci.md#the-comparison-of-times), which holds the whole rebuild to 1 s |

Measured on a MacBook Pro with an M5 Pro, optimised, median of 10: a change in the first of 50 steps 773 ms (50 steps computed), in the last one 39 ms (1 step), from an empty cache 773 ms. Before faces had names it was 757, 37 and 755. Of
that, about 40 % is the joining, a third Open CASCADE's check of every result and a tenth the merging of flat faces; the time of each grows with the body. During a rebuild of 1.5 s with
real joins the window stood still for 2 ms at the longest; a tab, a menu and a tree row react within 1 ms while a step is held. The tests of this page run clean under the thread
sanitizer, which does not see into Open CASCADE, and under the address sanitizer.

## Previews

A tool that is being set asks for the shape of the step it would add before it adds it (A-EVAL-1 P2, R-FEAT-008, #31). `hc_request_preview`
takes the command, applies it to a copy of the document and gives the plan of the part up to that step to `eval::Previewer` (`src/core/eval/preview.h`),
a thread of its own beside the rebuild. Only the newest request counts: a waiting one is replaced, and what an older one made is dropped. The
previewer evaluates against the shared cache, so it computes only the new step, and keeps nothing it made (`evaluate()` with `unkept`). The event
`preview_ready` says that a ghost is ready (also when the previewer's thread cannot start: `request()` calls the listener, and `start_thread()` is a protected seam that a test replaces with one that fails, `preview.a_thread_that_cannot_start_is_announced_with_its_failure`, so that the red ghost shows); `hc_take_preview` hands it over, `hc_cancel_preview` drops it.

`ghost_of()` makes the ghost from the body before and after the step: `kernel::changed_faces()` (`tessellate.cpp`) takes the faces that are new,
and the faces of the body before that are gone whole (the top of a slab that is cut off); two faces are the same when they share their surface
and its placement. `removes` is set when the body became smaller, and the mesh is coarse (`PREVIEW_CHORD_SHARE`, `PREVIEW_ANGLE`). A step that
cannot be built gives its failure instead of a mesh. The ghost needs only the volume and the box of each body (`kernel::volume_and_box()`, not
the whole `measure()`), and the previewer keeps those of the body before the step while that body stays the same (`Measured`), so a run of
previews measures it once (#247).

| Test | What it checks |
|---|---|
| `tests/core/preview_test.cpp` | The plan, the newest request wins, a failure, nothing is kept, a cut across the whole top shows the slab |
| `tests/benchmarks/preview_benchmark_test.cpp` | 100 previews of an extrude on a body of 200 faces: 95 % within 100 ms. Measured on the same MacBook Pro, optimised, nothing beside it: median 34 ms, 95th 36 ms (59 and 63 before #247) |

Where a preview's time goes, measured for #247 on the body of 200 faces: about three fifths is the join (Open CASCADE's boolean), a sixth the check of the
result, and the rest the step's own shape, the merging of flat faces and the ghost. Two things cost more than they had to and were taken out: the
test whether the new block touches the body (`kernel::gap()`, 13 ms) and the check on a single thread (11 ms, now 6 on all cores). On GitHub's
shared Mac, with 3 cores, the preview was about three times as slow as here (median 163 ms), while the single-thread calibration of the
[comparison of times](ci.md) counts that machine as only twice as slow, so the parallel parts of Open CASCADE weigh more there.

The tests set up their body with `preview_work::tower_of()`, which waits for the rebuild of the block before it sketches on its top: a command that
names a face waits only 100 ms for a rebuild and is then refused as busy, which under Node made the five preview tests fail once (#247).

## iPadOS and WebAssembly

Threads are assumed on both. The [smoke builds](smoke-builds.md) contain only the core. iPadOS has threads like the Mac, with the same 512 KB of stack. The `wasm` build is made with
`-pthread`, so a browser needs shared memory for it (a page served with COOP and COEP headers), and a thread has a stack of 2 MB there. There is no way to compute without a thread; if one cannot be
started, the steps fail with that reason. All tests of this page pass under Node. The 50 steps took 1071 ms there and the last step alone 52 ms, on the same MacBook Pro.

## Known limits

- **R-HIST-001.C8:** under 1 s for 50 steps holds on a fast Mac with little to spare. On the hardware floor it is probably not met; no such runner exists.
- **Some shapes are still computed on the thread of the window** (R-HIST-002.C1): finding the plane of a sketch on a face, and following projected edges, ask for the one body they need. It comes from the
  shared cache when it was built before. For blocks that is below a millisecond; with costly steps it will be felt, and belongs on the thread then.
- **Short chains.** Extrudes and push-pulls are the only steps that make shapes, so waiting steps, suppressing and steps "to check" are tested with steps made for the tests. Only a sketch can be "to check" in the app. Steps are switched off with `suppress_steps` ([The history of a part](history.md)).
- No shape cache in the project file (U6).
- A preview is measured for an extrude only; there are no fillet, hole or shell steps yet (R-FEAT-008 TC-1 in part).
- A mesh in another fineness than that of the screen is made on the thread of the caller.
