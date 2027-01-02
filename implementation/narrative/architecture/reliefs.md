---
title: Reliefs from pictures and models
---

# Reliefs from pictures and models

How a grayscale picture, or the surface of a model, becomes a body with a carved top, as the code is built (#98). It implements R-CAM-031 and R-CAM-032, the work of A-CAM-1, A-KERN-1, A-XCH-1 and A-API-1, on the screen DLG-CAM-05.

!!! warning "A relief cannot be milled yet"
    HackCAD has no toolpath for it: roughing and finishing are R-CAM-033 (#99). The panel, the milling job and the G-code say so, and name the relief. It can be printed or exported.

Two other things sound alike and are not this. [Text and artwork](decoration.md) are raised or sunk by one depth (`kernel/relief.h`). The [height map](height-map.md) of a circuit board is measured with the bit, so that a shallow cut follows a blank that is not flat (`cam/height_map.h`). In the code a relief from a picture is a *carving* (`carved_relief`), and what it is made from is a *depth picture*.

## What a member can do

**Carve a picture.** **Relief** is the last tool of the Model toolbar, and is also in the CAM toolbar. After **Choose image**, or when a picture is dropped on the view, white is high and black is low. **High is** turns that round. Width, maximum depth and base are typed, and the height follows the shape of the picture until the two are unlinked. With a **Stock thickness** the panel refuses a depth and base that do not fit into it.

**Make it softer.** **Smoothing** evens out steps and noise. **Edge fade** brings the edge to one level. Neither goes above the highest or below the lowest point of the relief.

**Carve a model.** **From a model** looks at a body, or at a mesh that was imported, from one of six sides, and takes the highest surface at each place. It starts in true scale; another depth flattens or stretches it, and **True scale** brings it back. The panel says what share of the surface is hidden under an overhang. **Save depth picture…** writes a PNG with 16 bits for use elsewhere.

**Put it on a part.** Without a face the relief lies under the XY plane with its middle at the origin. On a flat face it can be moved and turned; round a cylinder or a cone it is wrapped without being stretched. It is a body of its own, so sketches, pockets and Combine work on it. To sink a relief into a part, cut a pocket, make the relief in it and join the two with Combine.

**Change it later.** Everything but the picture is a setting of the step, and can be a formula. The picture file is not needed again.

## How the parts fit together

```mermaid
flowchart TD
  file["PNG or TIFF"] -->|"on another thread"| own["own readers<br/><small>core/carving/png_read, tiff_read</small>"]
  jpeg["JPEG"] --> qt["pixels from Qt or macOS<br/><small>shell/depth_picture_file</small>"]
  model["body or mesh"] --> seen["highest surface on a grid<br/><small>core/carving/from_model</small>"]
  own --> depths["depth picture, 16 bits<br/><small>core/carving/depths</small>"]
  qt --> depths
  seen --> depths
  depths --> kept["kept in the project as text"]
  kept --> poles["depth, smoothing, edge<br/><small>core/carving/poles</small>"]
  poles --> body["smooth top, sides and base<br/><small>core/kernel/carved</small>"]
```

| File | What it does |
|---|---|
| `include/hackcad/hc_depths.h`, `src/core/hc_depths.cpp` | The part of the C interface that reads, shows and writes depth pictures, without a project and on any thread |
| `src/core/carving/depths.h` | The depth picture: its limits, how it is reduced, and how it is kept as text |
| `src/core/carving/picture.h`, `png_read.cpp`, `tiff_read.cpp`, `png_write.cpp` | The readers of picture files, and the 16-bit PNG |
| `src/core/carving/from_model.h` | The depth picture of a model from one side |
| `src/core/carving/poles.h` | From samples to heights: depth, smoothing, edge fade, and how far the result is off |
| `src/core/carving/commands.cpp`, `views.cpp` | `add_carved_relief`, `edit_carved_relief`; `depths_of_relief`, `depths_of_model` |
| `src/core/kernel/spline_grid.h`, `carved.h`, `wrapped_round.h` | The smooth surface, the body around it, and wrapping round a cylinder or a cone |
| `src/core/eval/model_carving.h`, `face_place.h` | The step in the history, and where something flat goes on a face; the second is shared with artwork |
| `src/shell/relief_mode.h`, `relief_panel.h`, `relief_source.h` | The tool, its panel, and the rows for where the picture comes from |
| `src/shell/depth_picture_file.h`, `picture_bytes.h` | Reading a file beside the window; the second is shared with the [photos of boards](electronics-modules.md) |

## One smooth surface, not a facet per pixel

The body has to take part in trims, pockets and Combine. So Open CASCADE was measured first, with a relief of 100 × 100 mm and 10 mm deep. The times are in milliseconds: building, trimming to a circle, cutting a pocket, and meshing at 0.05 mm.

| Form | Grid | Faces | Build | Trim | Pocket | Mesh | Memory |
|---|---|---|---|---|---|---|---|
| Two triangles per cell | 30 × 30 | 1,799 | 144 | 180 | 37 | 50 | 185 MB |
| Two triangles per cell | 60 × 60 | 7,199 | 691 | 611 | 152 | 197 | 678 MB |
| Two triangles per cell | 100 × 100 | 19,999 | 2,182 | 1,804 | 490 | 584 | 1.85 GB |
| One cubic face | 200 × 200 | 6 | 6 | 381 | 393 | 1,165 | 367 MB |
| One cubic face | 400 × 400 | 6 | 13 | 1,149 | 1,272 | 38,054 | 5.1 GB |
| Cubic, 8 × 8 patches | 400 × 400 | 97 | 164 | 1,732 | 557 | 798 | 164 MB |
| Cubic, 12 × 12 patches | 600 × 600 | 193 | 640 | 2,740 | 854 | 1,932 | 195 MB |
| Cubic, 8 × 8 patches | 800 × 800 | 97 | 491 | 1,984 | 739 | 19,192 | 324 MB |

Measured with Open CASCADE 8.0.1 on an Apple silicon Mac that was busy with other work, so the times are a guide, not a promise.

A facet per pixel ends at about a hundredth of a megapixel. One large face is fast to make but not to draw. The body is therefore **one cubic surface with up to 400 points on its longer side, divided into patches of about 50 by 50**. The patches belong to one surface, so there is no crease between them. A picture with fewer samples gets fewer points.

Two things follow from the form:

- A point of the surface is a mean of the points around it. So it cannot go above the highest or below the lowest sample, and an even slope comes out exactly even.
- Detail finer than the points is rounded. A single bright dot keeps 44 % of its height, and a sharp step becomes a slope about three points wide. On a relief of 100 mm the points are 0.25 mm apart.

**The panel says how close it is.** It compares the surface with every kept sample, and gives the largest difference and the share of the area that is more than 0.05 mm off. A ramp is off by less than 0.000001 mm.

The finest relief, 400 points a side from a picture of 1,024 × 1,024, is made, checked, measured and meshed in about 1.4 s. That runs beside the window, like every rebuild.

## Volume and mesh of a surface with many spans

Two parts of the [kernel adapter](kernel.md) had to change for it:

- **Volume.** The exact method of Open CASCADE (`BRepGProp::VolumePropertiesGK`) took about 45 s for 400 × 400 points. A shape with a spline of more than 100 spans is measured by the plain method, which takes a fraction of a second.
- **Triangles for From a model.** The angle between triangles decides their number, not the distance from the surface: a 5° limit gave 3.1 million triangles and 84 s, 20° gives about 200,000 and 2 to 3 s. So the view uses 20° and 0.005 mm. Bodies with a diagonal over 500 mm use a hundred-thousandth of it.

## What the project keeps

The project keeps the samples as text, 16 bits each, at most 1,048,576 of them (about 2.8 MB). A larger picture is reduced by averaging whole areas, so no row is skipped. Its name, folder, date, place, colour profile and every comment in the file are left out. The samples are what is rebuilt, so the same project gives the same relief on every computer.

## Pictures from strangers

| Kind | Read |
|---|---|
| PNG | All forms: gray, colour, palette, see-through, interlaced, 1 to 16 bits |
| TIFF | 8 and 16 bits, gray or colour, in strips, plain or packed with LZW or Deflate. Tiles, a palette, CMYK, other packings, separate colour planes and numbers with a fraction are refused, and the message names which it is |
| JPEG | In 8 bits, through Qt or macOS. **The packages for Windows and Linux have no reader for it** and ask for a PNG (#459) |

HackCAD has its own readers for PNG and TIFF because the readers of Qt and of the systems differ: some reduce to 8 bits, some convert colours, and the packages have no TIFF. Colours become gray by ITU-R BT.601 (0.299 red, 0.587 green, 0.114 blue). What is see-through counts as black.

- The size is read from the head of the file. More than 100 million pixels, or a side over 65,535, is refused before anything is unpacked.
- Rows are unpacked one at a time and reduced at once, so memory does not grow with the picture.
- Every offset and count is checked against the file. Checksums of a PNG are compared. A TIFF cannot use the same bytes for many strips.
- Reading can be cancelled, and ends by itself after two minutes.

`tests/core/carving/picture_test.cpp` changes and cuts files at random and checks that each gives a picture or a reason.

## Decisions

| Decision | Why |
|---|---|
| The tool is in the Model toolbar of every project type | It makes a body, and needs no milling job |
| A relief made from a model is a picture of it as it was | It does not follow the model. The panel says so. Looking again takes seconds, and two bodies would depend on each other |
| Empty places are as low as the lowest place of the model | R-CAM-032 C5. So the relief has no holes |
| The width goes from the middle of the first column to the middle of the last | The ramp then has its full depth at both edges |
| The edge fades to the highest level of a relief that is carved in, and to the lowest of one that stands on a face | So it meets the surface around it |
| Smoothing gets narrower towards the edge | Otherwise it would pull the edge in |
| A new relief is 100 mm wide, 5 mm deep and has a base of 3 mm (4, 1/4 and 1/8 in) | Values of our own; no source gives any |

## Tests

`tests/core/carving/` checks the readers, the heights, the body, the looks at a model and the C interface. `tests/core/cam/proposals_test.cpp` checks that a job names a relief. `tests/shell/depth_picture_file_test.cpp` and `viewport_relief_test.cpp` do it in the window, at 100 % and at 200 %. `tests/shell/screens/dlg_relief.cpp` compares the panel with its clauses.

## Known limits

- **Not milled,** not simulated, and not part of the time of a job (#99). No relief has been printed or cut.
- **Detail** is limited to 400 points on the longer side. A larger relief does not get more of them: on 1 m they are 2.5 mm apart.
- **The profile of a picture is not used.** Gamma, colour profiles and the direction in which a phone was held are ignored: turn the picture first.
- **JPEG** is not read in the packages for Windows and Linux. On the others a colour JPEG above about 67 million pixels is refused by Qt's limit for memory. Two computers can read a JPEG with a difference of one shade in 256; the samples in the project are then fixed.
- **A photo is not a depth picture.** Light and shadow become hills and valleys.
- **A saved depth picture** has no size in mm. Its proportions come from its pixels, about 0.2 % off at most.
- **Overhangs** are lost: a picture has one height for each place.
- **On a cylinder or cone** the relief cannot go all the way round, and x and y are not used; the click is its middle.
- **Reasons stay in English** when they come from the core, as with [Joinery](joinery.md#known-limits).

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2027-01-01 | The page: reliefs from pictures and models (#98) |
