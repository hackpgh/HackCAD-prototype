---
title: Kernel adapter
---

# Kernel adapter

How a command from the app becomes a solid and then triangles. It realizes A-KERN-1 and implements
R-FEAT-001. How commands are checked and kept is on [Document store and C interface](document.md).

Every test case passed on macOS, Linux and Windows on 14 December 2026, in run 49278025336; the core tests also passed the
memory and leak checks on Linux.

## From a command to a mesh

```mermaid
flowchart TD
  shell["Shell, in C"] -->|"hc_execute(JSON)"| document["core::Document<br/><small>checks and keeps the settings</small>"]
  document -->|"plan: steps with their values"| worker["eval::Worker<br/><small>on a thread of its own, with a cache</small>"]
  worker -->|profile, distance| feature["features::evaluate<br/><small>pure function</small>"]
  feature --> extrude["kernel::extrude"]
  extrude -->|kernel::Shape| tessellate["kernel::tessellate"]
  tessellate -->|kernel::Mesh| results["the results on the screen"]
  results -->|"hc_fetch_mesh: hc_mesh, plain arrays"| shell
```

`hc_execute` only keeps the settings and asks for a rebuild. The geometry is computed on a thread of the core and kept in a cache:
[Rebuilding the model](rebuilding.md).

| File in `src/core/` | What it does |
|---|---|
| `kernel/kernel.h` | All that the rest of HackCAD sees of the adapter: own types, no Open CASCADE |
| `kernel/extrude.cpp` | Outlines to faces to a solid, and the checks of the outlines |
| `kernel/solid.cpp` | Box, join, cut, intersect, measuring, and the check of every shape that leaves the adapter |
| `kernel/tessellate.cpp` | Solid to triangles and edge lines |
| `kernel/face.cpp` | Origin and axes of a flat face, and the plane that touches a curved one |
| `kernel/project.cpp` | Which two faces meet in an edge, and what an edge becomes on a plane ([Projected edges](projected-edges.md)) |
| `kernel/inside.h` | Shared inside the adapter, with Open CASCADE types |
| `kernel/retry.h` | Trying an operation again with a wider tolerance |
| `features/extrude.h` | The extrude feature: inputs and settings in, solid or reason out |
| `bodies.h` | The shape of one body at once, from the cache or computed, for [sketches on faces](sketches.md) and [projected edges](projected-edges.md) |
| `eval/` | The steps, the cache and the thread ([Rebuilding the model](rebuilding.md)) |
| `hc_api.cpp` | The C interface: keeps exceptions in, packs meshes |

## The boundary

CMake compiles the adapter as `hackcad_kernel` and gives Open CASCADE's headers to nothing else; its objects then become
part of `hackcad_core`. Code outside `src/core/kernel/` that includes one does not compile, and the test
`build.kernel_boundary` checks that, and that the programs load Open CASCADE as shared libraries and none of its viewer
modules.

Every operation returns a `kernel::Result<T>`: the value, or a `Failure` with an error and a sentence for people.
`guarded()` turns every exception into a `Failure`, and `checked()` refuses a shape that fails Open CASCADE's own check or
is not closed.

| Error | When |
|---|---|
| `open_profile` | The outline is empty or does not close within 0.000001 mm |
| `self_crossing` | An outline crosses, touches or runs back over itself or another outline |
| `hole_outside` | A hole is outside the outline or inside another hole |
| `zero_distance` | The solid would be 0.001 mm thick or less; also for a negative distance |
| `direction_in_plane` | The direction runs along the profile |
| `bad_input` | Not a finite number, beyond 1 km, a piece shorter than 0.00001 mm, an arc whose three points lie on a line, a tolerance below 0.0001 mm, an angle outside 1° to 90° |
| `empty_result` | A cut or intersection leaves nothing |
| `kernel_failure` | Open CASCADE failed or made a faulty shape, also with the wider tolerances |
| `out_of_memory` | There was not enough memory |

Open CASCADE's check accepts outlines that touch at a corner or run back over themselves, so `corners_touch()` and
`folds_back()` look for those first.

## Threads

Which thread calls the adapter is on [Rebuilding the model](rebuilding.md#who-owns-what). A `Shape` never changes, so several threads may use the same one. Two things in Open CASCADE would break that, and the
adapter avoids both: it keeps a mesh inside the shape, so `tessellate()` works on a copy, and a boolean may widen the
tolerances of its inputs, so `combine()` forbids it with `SetNonDestructive`.

## Meshes

- Faces do not share points, so a sharp edge keeps the normals of both sides. Normals come from the true surface.
- Faces, edges and corners are numbered from 1 in the order of the shape. The numbers hold for one shape only: they can
  change when a setting changes. What lasts are the [names](naming.md), made from the history that `extrude_traced()`, `combine_traced()`, `round_edges()` and `bevel_edges()` give.
- The points of an edge line are points of the triangles beside it.
- The line where a cylinder closes on itself is an edge with a number and a line. A view that should not show it has to
  recognise it: both sides of it are the same face.
- `hc_fetch_mesh` gives `float` numbers, the adapter `double`. At 1 m from the origin a `float` is exact to 0.00006 mm.
- The mesh belongs to the caller, also after `hc_destroy`, until `hc_free_mesh`.

The header is also compiled as C11, by `tests/core/hc_contract.c`. That is why the project has C as a second language.

## Flat faces and tangent planes

`flat_face()` gives the plane for a [sketch on a face](sketches.md): the centroid, the normal out of the body, the X axis along the longest straight edge, and how
wide and high the face is along its axes. `tangent_plane()` gives the plane that touches a curved face at the point nearest to a given one. Both take the number of the
face, so a caller first finds the number that belongs to a [name](naming.md).

## Known limits

- **Mesh tolerances on leaning or cut round faces.** In a trial with 1,500 random solids, all 375 cylinders extruded
  square to their profile kept both tolerances. Of the other 1,125, 2 exceeded the chord tolerance (by up to 1.5 times) and
  12 the angle, mostly by less than 2 times; one sliver face, 0.12 mm high and 860 mm wide, by 16 times.
  Long, thin, leaning cylinders also get very many triangles, up to 300,000.
- **Volumes.** Exact to rounding for straight and leaning extrudes, and to about 0.2 parts in a million where round faces
  cut each other, in 300 random pairs. The surface area uses the plain method and was not compared there.
- **Speed.** An outline of 1,000 straight pieces takes 0.2 s to extrude, one of 4,000 takes 1.7 s (Apple silicon): the check
  for crossings compares every pair.
- **Not there yet:** the history of faces through an operation (A-KERN-1 P6).
- The memory checks cover HackCAD's code, not the inside of Open CASCADE.
