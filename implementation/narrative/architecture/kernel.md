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
| `kernel/outline.cpp` | Flat outlines as Open CASCADE wires and faces, shared by extrude, revolve, sweep and loft; `plane_and_face()` is the first step of a solid of one profile, with the one failure for an unusable plane |
| `kernel/revolve.cpp` | A profile turned about an axis, and the faces each piece of it made ([Revolve, sweep and loft](#revolve-sweep-and-loft)) |
| `kernel/path.cpp` | Paths: connected lines, arcs and splines joined into one chain, in any order; `point_along()`, the point and direction of a piece of a path at a distance along it, shared by `stations()` and the copies along a path in `motion.cpp` (#248) |
| `kernel/sweep.cpp` | A profile, or a circle of a diameter, moved along a path, following it or kept upright; `through_cut()` (in `trace.cpp`) gives the faces of its cut the history of what was cut, as `edge_profile.cpp` does |
| `kernel/follow.cpp` | A path laid onto a flat face and the flat or round faces that join it smoothly, as a sticker is put on |
| `kernel/loft.cpp` | A solid through profiles in order, with guide curves |
| `kernel/solid.cpp` | Box, join, cut, intersect, measuring, and the check of every shape that leaves the adapter |
| `kernel/shell.cpp`, `kernel/draft.cpp`, `kernel/shell_work.h` | Hollowing a body and leaning its faces ([Shell and draft](shells.md)); the header holds the kernel headers and names the two share |
| `kernel/split.cpp` | The loops where a plane cuts a shape, and the halves ([Split and two-part enclosure](splits.md)) |
| `kernel/edge_profile.cpp` | A profile swept along picked edges ([Edge profile](edge-profiles.md)) |
| `kernel/tessellate.cpp`, `kernel/meshing.h` | Solid to triangles and edge lines |
| `kernel/accurate_mesh.cpp` | The same for a file, measured and made finer where it is over the tolerance ([Export](export.md#how-exact-a-mesh-is)) |
| `kernel/step.h`, `kernel/step_common.h`, `kernel/step_read.cpp`, `kernel/step_write.cpp` | STEP files, from bytes and to bytes ([Import](import.md), [Export](export.md#step)). Reading checks the text before the kernel sees it |
| `kernel/shape_read.h`, `kernel/shape_words.h`, `kernel/shape_sound.h`, each with its `.cpp` | [Shapes kept as text](#shapes-kept-as-text): the reader, its numbers, curves and surfaces, and whether the parts fit together |
| `kernel/face.cpp` | Origin and axes of a flat face, and the plane that touches a curved one |
| `kernel/project.cpp` | Which two faces meet in an edge, and what an edge becomes on a plane ([Projected edges](projected-edges.md)) |
| `kernel/shadows.h` | Shared by the files of the adapter that lay edges flat (`project.cpp`, `hidden_lines.cpp`, `cut_face.cpp`): `shadow_of(edge, plane)`, what an edge becomes on a plane at right angles to it, a true line, circle, arc or ellipse where it is one. It includes Open CASCADE, so nothing outside the folder may include it (#67) |
| `kernel/inside.h` | Shared inside the adapter, with Open CASCADE types: `guarded()`, `ready()` ([Threads](#threads)), `checked()`, and `oriented_solid()`, which turns a solid the kernel made inside out (extrude, revolve, sweep and loft call it before `checked()`) |
| `kernel/retry.h` | Trying an operation again with a wider tolerance |
| `features/extrude.h` | The extrude feature: inputs and settings in, solid or reason out |
| `features/shape_commands.h`, `eval/model_shapes.h` | The commands and the steps of Revolve, Sweep and Loft, which call the operations above ([Extrude, Revolve, Sweep and Loft](model-tools.md)) |
| `bodies.h` | The shape of one body at once, from the cache or computed, for [sketches on faces](sketches.md) and [projected edges](projected-edges.md) |
| `eval/` | The steps, the cache and the thread ([Rebuilding the model](rebuilding.md)) |
| `hc_api.cpp` | The C interface: keeps exceptions in, packs meshes |

## The boundary

CMake compiles the adapter as `hackcad_kernel` and gives Open CASCADE's headers to nothing else; its objects then become
part of `hackcad_core`. Code outside `src/core/kernel/` that includes one does not compile, and the test
`build.kernel_boundary` checks that, that the programs load Open CASCADE as shared libraries and none of its modules that draw,
and that nothing in HackCAD uses its viewer. Three viewer modules (TKService, TKV3d, TKVCAF) are loaded all the same, because the kernel's
STEP module is linked to them; with it a program loads 27 libraries of the kernel instead of 16.

Every operation returns a `kernel::Result<T>`: the value, or a `Failure` with an error and a sentence for people.
`guarded()` turns every exception into a `Failure`, and `checked()` refuses a shape that fails Open CASCADE's own check or
is not closed. The check runs on all cores (`BRepCheck_Analyzer` in parallel); on one it took a fifth of a preview of a body of 200 faces (#247).

`gap()` (`push.cpp`) is 0 when a corner of one shape lies in or within 0.0000001 mm of the other solid, tested with one classifier per solid;
only when no corner does it measures the distance between the shells, so Open CASCADE does not classify the whole solid again for every
pair of faces. A join that only touches the body is found this way in well under a millisecond instead of 13 ms.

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
| `profile_crosses_axis` | A revolved profile lies on both sides of its axis (touching the axis is fine) |
| `axis_not_in_plane` | The axis of a revolve does not lie in the plane of its profile |
| `path_too_tight` | A path bends more tightly than the profile reaches across it; the failure says where, in mm along the path |
| `path_leaves_face` | A path laid onto a face runs off it; the failure says where, in mm along the path |
| `guide_misses_profile` | A guide curve of a loft passes a profile at more than 0.01 mm |
| `same_plane` | Two neighbouring profiles of a loft lie in one plane |

Open CASCADE's check accepts outlines that touch at a corner or run back over themselves, so `corners_touch()` and
`folds_back()` look for those first.

## Shapes kept as text

A mirror that is no longer linked and every imported body keep their shape in the project, as text in Open CASCADE's own format. The kernel's
reader, `BRepTools::Read`, trusts that text: a number that points at a surface that is not there, or a count that is too large, ended the app
(#306). `guarded()` does not help, because an invalid memory access is not an exception.

`shape_of()` reads the same format instead, so older projects open as before. It is the only reader; `shape_from_text()` (`motion.cpp`) and
`kept_shape()` (`step_read.cpp`) call it. Any text gives a shape or a `Failure`:

| Part | What it refuses |
|---|---|
| `shape_words` | Numbers that are not finite, counts larger than the text that is left could hold, curves and surfaces inside one another more than 12 deep, sizes of 0, weights outside 0.001 to 1,000, points of a curve beyond 10 km |
| `shape_read` | References to a table entry or a shape that is not there or comes later, places that are not a turn, shift or mirror, shapes that are not made of the next smaller kind, one shape used more than 100 times per entry, a tolerance above 10 mm, words left over |
| `shape_sound` | An edge that ends beyond its curve or goes round a circle more than once, an edge without its two corners or with corners elsewhere, an edge whose line on a face is not where the edge is |

A mirror whose list of face names does not fit its number of faces is refused too (`kept_copy()` in `model_mirrors.cpp`). Switching Keep linked off
reads the text back before the link is given up, so a copy that could not be read later stays linked.

Compared with the kernel's reader on 1,256 shapes that the core tests make, every shape that the kernel reads came back the same. It takes as
long as before or less for shapes up to 100 KB; one of 800 KB takes 6 ms instead of 4 (Apple silicon).

**To take a new kind of curve or surface,** or a change of the format in a newer Open CASCADE: add it to `shape_words.cpp`, and a shape that has it
to `SHAPES` in `tests/core/kept_shape_test.cpp`. That test reads every shape with 150 random changes in a process of its own.

## Threads

Which thread calls the adapter is on [Rebuilding the model](rebuilding.md#who-owns-what). A `Shape` never changes, so several threads may use the same one. Two things in Open CASCADE would break that, and the
adapter avoids both: it keeps a mesh inside the shape, so `tessellate()` works on a copy, and a boolean may widen the
tolerances of its inputs, so `combine()` forbids it with `SetNonDestructive`.

Open CASCADE also has variables that all threads share, without a lock (#419). Two kinds matter to HackCAD:

- **Made on first use.** `BRepLib::Plane()` makes the plane of all flat edges when it is first asked for. Two threads that hid the
  lines of a shape at that moment could each make one, and one of them then used a plane that was already gone: the app
  crashed. `ready()` makes such values once. `guarded()` calls it, so it runs before the first operation, whichever that is,
  and the other threads wait for it. It does not run while the program loads, when the kernel's libraries may not be ready.
- **Written on every use.** `Contap_HContTool` keeps the limits of the face whose outline is searched for. Two views made together
  could overwrite each other's limits, and a vase then lost the outline of its side or got a wrong one, without an error.
  `find_outlines()` in `hidden_lines.cpp` lets one view at a time do that part. Finding what lies behind what still runs side
  by side; for a plate with 225 holes it took 107 ms, and the outlines 19 ms.

`first_use_test` starts a new process for every try, with 8 threads that begin together. On a Mac with 18 cores:

| What the threads do | Without the change | With it |
|---|---|---|
| Hide the lines of a block, first use | 23 of 300 processes crashed | 0 of 300 |
| Ask for the shared plane, first use | 298 of 300 made it more than once or crashed | 0 of 200 |
| Hide the lines of vases of different sizes, 20 times each | 4 of 10 processes got wrong lines | 0 of 40 |

The source of Open CASCADE 8.0.1 was searched for more such variables in the modules HackCAD links. These were read and left as they are:

| Variable | Why it is left |
|---|---|
| `FEmTool_LinearTension`, `LinearJerk`, `LinearFlexion`: tables made again when the order changes | Only smoothing by weights uses them, which HackCAD does not ask for in lofts or curves. **Asking for it would need a lock** |
| `AdvApp2Var_MathBase`: `mmcmher_` | Nothing in the kernel calls the two functions that fill it |
| `ShapeExtend`, `ShapeAlgo`, `ShapeProcess_OperLibrary`: set up once | Only reading and writing STEP does it, and `step_lock()` lets one thread at a time do that |
| `ShapeBuild::PlaneXOY()`: made on first use as the plane above | Nothing HackCAD uses calls it |
| `TopOpeBRep`, `TopOpeBRepDS`, `TopOpeBRepBuild`: maps and lists of the old booleans | HackCAD's booleans are the newer `BOPAlgo`; the part that fillets still use does not reach them, as far as the source shows |
| `BRepLib::Precision`, `BRepMesh_IncrementalMesh` in parallel, the handler of `GeomTools` | Only their setters change them, and HackCAD calls none |
| Counters and switches for tracing | They are compiled out, or only counted and never read |

This list comes from reading the source, not from a tool that watches threads. Look again when Open CASCADE is updated.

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

## Revolve, sweep and loft

Built with issue #30 (R-FEAT-005 to R-FEAT-007). The three take the outlines of [sketch](sketches.md) regions as
extrude does (`outline.cpp`) and give a solid and a history, so the [names](naming.md) of their faces come from the
pieces of the profile, its ends and the path. Extrude, revolve and sweep start from `profile_plane()` or `plane_and_face()`, and all four
orient their solid with `oriented_solid()` before `checked()`; the two loft branches, with and without guides, end in
one `finish_loft()` (since #237).

- **Revolve** turns the profile by `BRepPrimAPI_MakeRevol`. For a full turn Open CASCADE does not report the face that
  a piece touching the axis at one end made (it does for the other pieces), so `swept_by()` finds it as the face through
  the middle of that piece. A piece lying on the axis makes no face.
- **Sweep** moves the profile with `BRepOffsetAPI_MakePipeShell`: following the path (corrected Frenet) or kept upright
  (a fixed direction), with sharp corners mitred. Before it, the profile's reach across the path is compared with the
  radius of each bend (`path_too_tight`). On a followed face the path is first laid onto the faces (`follow.cpp`), and
  a second wire along their normals keeps the profile upright to them (falling back to following the path when that
  fails); there the kernel may leave the ends open, so `capped()` closes them with flat
  faces from the open outlines.
- **Loft** goes through the profiles with `BRepOffsetAPI_ThruSections`, its own `CheckCompatibility` matching the start points
  of the profiles for the least twist. A guide
  curve is honoured by lofting each neighbouring pair through 8 extra sections taken from the plain loft and widened to
  touch the guides (`guided_section()`).

## Known limits

- **Mesh tolerances on leaning or cut round faces.** In a trial with 1,500 random solids, all 375 cylinders extruded
  square to their profile kept both tolerances. Of the other 1,125, 2 exceeded the chord tolerance (by up to 1.5 times) and
  12 the angle, mostly by less than 2 times; one sliver face, 0.12 mm high and 860 mm wide, by 16 times.
  Long, thin, leaning cylinders also get very many triangles, up to 300,000.
- **Volumes.** Exact to rounding for straight and leaning extrudes, and to about 0.2 parts in a million where round faces
  cut each other, in 300 random pairs. The surface area uses the plain method and was not compared there.
- **A spline surface with more than 100 spans** is measured by the plain method, as the exact one takes up to 45 s ([Reliefs](reliefs.md#volume-and-mesh-of-a-surface-with-many-spans)).
- **Speed.** An outline of 1,000 straight pieces takes 0.2 s to extrude, one of 4,000 takes 1.7 s (Apple silicon): the check
  for crossings compares every pair.
- **Revolve, sweep and loft:** no edge of a body as an axis or a path yet; a followed face must start flat. Laying a
  path onto faces is the slow part: the test that follows a face round a corner takes about 1 s, the loft with a guide
  0.3 s, every other revolve, sweep and loft test 0.02 to 0.07 s (Apple silicon, `ctest`).
- **A kept shape made to do harm** cannot make the reader fail in any way that was found, in 1.45 million altered texts. A consistent shape of extreme
  size can still be slow to draw (about 20 s for a round surface with one point of it moved 1 km away), and the kernel may have faults that
  a consistent shape reaches.
- **Not there yet:** the history of faces through an operation (A-KERN-1 P6).
- The memory checks cover HackCAD's code, not the inside of Open CASCADE.
