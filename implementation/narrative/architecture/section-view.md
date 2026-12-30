---
title: The section view
---

# The section view

How the 3D view is cut open along a plane to look inside, as the code on `main` is built (#69). It implements R-VIEW-006 on the screen
SCR-SHELL-07 for UC-SHELL-04. It is a way of looking: no step, no change of the document, nothing in an export or in the picture of the
project. Sections on paper are something else, see [Drawing sheets](drawings.md#sections-and-details).

| File | What it does |
|---|---|
| `src/render/cut.h` | `Cut`: the plane that hides what is in front of it; `cap()`: the cut face of one body; `Slice`: the cut faces of a scene |
| `src/render/scene.cpp`, `scene_pick.cpp` | `Scene::set_cut()` and `slice()` in the first. `pick()`, the edges and corners, and `inside()`, in the second, find only what is left |
| `src/render/shaders.h`, `renderer_pen.cpp` | Faces are discarded and edges cut off in front of the plane; the cut faces in the colour of their body, with lines from the lower left to the upper right on the screen |
| `src/shell/viewport.h` | `setCut()`, for the full and the lighter meshes alike, and `wholePicture()`, the picture of the project without the cut |
| `src/shell/section_mode.h` | `SectionMode`: a [workspace mode](adding-a-feature.md#a-new-workspace-mode) and a [layer](viewport.md#layers): the plane, its rectangle and arrow, the chip |
| `src/shell/section_panel.h` | `SectionPanel`: the plane, the offset, Flip, Close section and Done. It knows nothing of the view |
| `src/shell/view_pill.h` | `ViewPill`: the chip "Section on", and the pill of the [status block](status-block.md) |

```mermaid
flowchart LR
  panel["SectionPanel"] <--> mode["SectionMode<br/><small>plane, offset, side</small>"]
  arrow["Arrow in the view"] --> mode
  mode -->|"setCut()"| view["Viewport"]
  view --> scene["render::Scene<br/><small>slice(): cut faces, search</small>"]
  scene --> renderer["Renderer<br/><small>hides, hatches</small>"]
```

## Using it

View ▸ Section, or "section" in the command search, opens the panel in the properties. The plane stands at first through the middle of the
model, and of front, top and right it is the one most square to the view. What is nearer than the plane goes.

- **The plane.** Front, Top, Right, or Pick a face, which waits for a click on a flat face. A curved one is refused with "Pick a flat face"
  and the plane stays.
- **The offset** is typed, stepped with the arrow keys, or changed with the arrow in the view, whose steps suit the zoom. A positive one goes away from
  the eye, or into the body from a picked face. "The plane doesn't touch the model" says that nothing is cut; everything is shown then.
- **Flip** shows the other side.
- **Done**, starting a tool, or another workspace closes the panel and keeps the cut. The chip "Section on" at the top of the view says so and opens the panel again.
- **Close section** and Esc bring the whole model back, and so does opening another project.

A sketch can be open meanwhile. Tools and selection work on what is still seen; a cut face counts as its body, and no face of it can be picked.

## The cut faces

`cap()` takes the triangles of a body that the plane goes through, and fills what lies inside their crossings, holes left out. It works on the full
mesh, also while lighter meshes are drawn. The cut lies 0.001 mm behind the plane that was asked for, so that a face lying in the plane is always replaced by
a cut face and never flickers. The rectangle that stands for the plane is about a tenth larger than the model and lies a little behind the
cut faces, so that they keep the colour of their body. Only bodies are cut: sketches, planes and the grid stay whole.

## Measured

On an Apple M5 Pro, not on the hardware floor, with 500,000 triangles and the plane moved in every frame:

| What | Without a cut | With the cut |
|---|---|---|
| A whole picture off the screen, 1204 × 472 pixels | 1.55 ms | 2.83 ms |
| The same, 2408 × 944 pixels | 2.38 ms | 3.59 ms |
| Work on the processor for one step (`section_drag_500k`) | - | 0.97 ms (median), 1.54 ms at most |

The clause asks for 30 frames per second, 33 ms each, on the floor. That is the manual test R-VIEW-006 TC-3 on the shop's reference PC, not done yet.

## Tests

| Test | What it checks |
|---|---|
| `viewport_display_test` | A section in each of the four [displays](viewport.md#the-four-displays), and that nothing it took away can be picked |
| `Cut.*` in `tests/render/cut_test.cpp` | The cut faces of a hollow box and a round part, a plane in a face and beside the model, and that searching, edges and boxes find only what is left |
| `viewport_section_test` | R-VIEW-006 TC-1 and TC-2 and the panel in the whole window: a wall measured on the screen, that nothing of the project changes, every way in, the arrow, typed offsets, a plane beside the model, a picked and a curved face, Esc and tools, the picture of the project. Needs a graphics device; a second time at 200 % |
| `orbit_benchmark` | `section_drag_500k`, for the [comparison of times](ci.md#the-comparison-of-times) |
| `screens_test`, `appearance_test` | SCR-SHELL-07 with the panel, after Done, beside the model and on a curved face |

## Known limits

- One plane at a time; it is not kept with the project.
- The filling needs a closed body. An open mesh from a file has no certain inside, and its cut face can be wrong where it is open.
- In a view along an axis without perspective, a click exactly on the edge between two triangles finds nothing. That was so before the section view.
