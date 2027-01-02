---
title: Decoration and inlay
---

# Decoration and inlay

How a member puts text, a drawing or a measuring scale on a part, writes text in a sketch, and makes an inlay with its insert, as the code on `main`
is built (#80). It implements R-FEAT-027, R-FEAT-028, R-FEAT-029, R-SKT-042 and R-WOOD-015, the work of A-EVAL-1, A-KERN-1, A-XCH-1, A-FILE-1, A-SKT-1
and A-UI-1, on the screens SCR-MODEL-14, SCR-SKETCH-05 and SCR-WOOD-07. Here each shape has one depth; a picture whose shades become depths is a
[relief](reliefs.md).

## What a member can do

**Raise or engrave text.** With **Text** a click on a face puts words there. They stand out of the face (Emboss) or go into it (Engrave), on flat, round
and conical faces. **Through** cuts them out as a stencil. On a flat face the words can be dragged; they snap to its middle.

**Use a drawing.** An SVG or DXF file that is dropped on a face comes in at the size stored in it, and a typed width changes it exactly. The panel says how
many outlines are closed and open, rings the open ends, and closes gaps under 0.01 mm when asked. The drawing is kept in the project; the file is not needed again.

**Engrave a scale.** A rule with ticks and numbers starts at the middle of a round opening, or stands in the middle of the face. The preset **Fence scale**
makes the two rules of a router table: front to back, with zero at the bit.

**Write in a sketch.** The sketch tool **Text** makes one line of words. Its outlines can be extruded, cut or used for an inlay, and its height can be a parameter.

**Make an inlay.** **Inlay** takes a closed shape of a sketch, or a drawing, and makes a pocket and an insert in one step. The insert is smaller by the
chosen fit. The panel says which bit cuts the corners, and marks what that bit cannot reach.

## How the parts fit together

```mermaid
flowchart TD
  words["words and a font"] --> outlines["flat outlines<br/><small>core/artwork</small>"]
  file["SVG or DXF file"] -->|"on another thread"| outlines
  scale["a scale"] --> outlines
  outlines --> sketch["text in a sketch<br/><small>core/sketch/text_commands.cpp</small>"]
  outlines --> artwork["step: raise or sink<br/><small>core/eval/model_artwork.cpp</small>"]
  sketch --> artwork
  outlines --> pair["outlines of pocket and insert<br/><small>core/inlay</small>"]
  sketch --> pair
  pair --> inlay["step: pocket and insert<br/><small>core/eval/model_inlay.cpp</small>"]
  artwork --> relief["on the face<br/><small>core/kernel/relief.cpp</small>"]
  inlay --> relief
```

| File | What it does |
|---|---|
| `src/core/artwork/font.h`, `text.h`, `words.h` | Reads the font that comes with HackCAD, and sets a line of text |
| `src/core/artwork/drawing.h`, `svg.cpp`, `colour.cpp`, `dxf.cpp` | Read a drawing into exact curves, with the limits for files from outside |
| `src/core/artwork/outlines.h`, `stroke.h` | Which outlines are holes of which, and the thinnest line of a shape |
| `src/core/artwork/scale.h` | Ticks and numbers of a scale |
| `src/core/hc_drawing.cpp` | The part of the C interface that reads a drawing, without a project and on any thread |
| `src/core/kernel/relief.h`, `relief_direct.h`, `apart.h` | Raise shapes from a face or sink them in |
| `src/core/inlay/shape.h`, `rings.h` | The corners a bit leaves, what it cannot reach, and the smaller outline of the insert |
| `src/core/eval/model_artwork.h`, `model_inlay.h` | The two steps in the history |
| `src/core/sketch/text_commands.h` | Writes, changes and deletes a text of a sketch |
| `src/shell/artwork_mode.h`, `artwork_panel.h` | The tools Text and Engrave |
| `src/shell/inlay_mode.h`, `inlay_panel.h`, `bit_picture.h` | The tool Inlay, and the picture of the bit |
| `src/shell/sketch_text.h`, `sketch_text_panel.h` | The tool Text in a [sketch](sketch-drawing.md) |
| `src/shell/text_fields.h`, `drawing_fields.h`, `place_fields.h` | Rows that these panels share |
| `src/shell/font_letters.h` | Outlines of the letters of a font that is installed on the computer |
| `src/shell/drawing_file.h`, `drawing_drop.h` | Read a file without blocking the window, and take one that is dropped on the view |

## Letters are kept, not fonts

HackCAD comes with one font, Inter Bold (licence OFL-1.1, see `docs/dependencies.md`); the core reads its outlines itself. For a font of the computer the
window passes the outline of each letter to the core. In both cases the outlines are stored in the project. A computer without the font therefore shows the same
part, and says that the words can be changed only in another font.

## Files from outside

A drawing file is read by the core's own readers, not by a library. A file over 50 MB or 100,000 curves is refused, nesting is limited, and scripts, links and
entities are never followed. A damaged file gives a reason instead of a part. Every number of a curve is checked, not only the box round it, so that what is
accepted can be read again from the project. In an SVG the letters looked at are counted, those of a copied part and of a style rule each time they are used;
at more than 200,000,000 the file is refused (`MOST_WORK` in `svg.cpp`). Lines, arcs, ellipses and splines up to the third degree stay exact; higher splines
become eight cubic curves for each span.

## Many shapes on one face

A scale has hundreds of shapes and a drawing can have thousands. The boolean operations of Open CASCADE compare each with each, which takes too long. On a flat
face, shapes that stand alone, inside the face and clear of each other and of everything else on the body, are therefore set into it directly: the face gets their
outlines as holes, and their walls and ends are added. Only the rest goes through a boolean operation: shapes that touch, run over the edge, go through the part
or lie on a round face.

## The two outlines of an inlay

A round bit leaves a radius in every inside corner. The corners of the pocket and the matching ones of the insert are rounded to it, so that both parts
have the same shape, and then the insert is made smaller all round by the fit. The largest of the bits 1/4, 1/8 and 1/16 in that reaches every part of the shape is
chosen. A pointed tip always loses a little; up to 3/8 in counts as a rounded corner.

## Tests

`tests/core/artwork/` checks the readers, the letters, the scales and the shapes on flat and round faces, `tests/core/inlay/` the two outlines and the
bodies. `tests/shell/viewport_artwork_test.cpp`, `viewport_inlay_test.cpp` and `viewport_sketch_text_test.cpp` do the same in the window with clicks and dropped
files, at 100 % and at 200 %. The screens are compared with their clauses by `tests/shell/screens/`.

## Known limits

- **Not cut or printed yet.** Sizes were measured in the model only (R-WOOD-015 TC-M1 is open).
- **Numbers without a published source:** the gaps for Tight and Loose, the sizes of ticks and numbers of a scale, the start height of 0.6 mm and the 3/8 in for
  a tip are HackCAD's own. Try the fit in scrap.
- **Text in a drawing file is left out** and counted: turn it into paths first. Clip paths, masks, patterns, markers, pictures, the gaps of dashed lines, style rules with more than one name, class or ID, unknown colours and the rest of a damaged path in SVG,
  and hatches, meshes, dimensions and tilted entities in DXF are not read either. The panel names them: "not read as drawn: HATCH (2)". What a DXF file hides, by a layer, by itself or on a paper layout, is not drawn and is named too, and so is a style sheet in another file. Compressed SVG and binary DXF files are refused.
- **The limit for style sheets and copies is our own**, measured on one Mac: the worst file found took 1.5 s of computing time until it was refused. Rules beyond
  the first 20,000 of a file are not used, and the panel says so.
- **A white shape over a black one** in an SVG is not a hole, and an outline that crosses itself is refused.
- **Letters are set one after the other.** Pairs are not moved closer together; scripts that join or reorder letters are not set correctly.
- **No preview while a finished step is changed.** OK shows the result.
- **Slower with many shapes** that touch, run over the edge, go through the part or lie on a round face.
- **A drawing for an inlay cannot be dragged**, only placed by numbers.
- **The insert is not a row of the [cut list](cut-list.md)**, because it is made on the CNC machine: a line below the list names it, and it gets its row and its
  piece in the lumber order when its process is set to cut. The stock library has no thin maple; a member adds it as a stock.
- **Copies of a sketch** by Mirror, Offset, placing or the library have the line of a text without its letters.
- **Reasons stay in English**, as with [Joinery](joinery.md#known-limits).

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-27 | The page: text, drawings and scales on a face, text in a sketch, inlay (#80) |
| 2 | 2026-12-27 | The insert and the cut list (#81) |
| 3 | 2026-12-30 | Every number of a drawing is checked, and one limit for style sheets and copies (#381) |
| 4 | 2026-12-31 | What is not read is named; `SOLID` and `TRACE` are filled shapes (#100) |
| 5 | 2026-12-31 | Style rules, colours and damaged paths that are not read are named (#100) |
| 6 | 2027-01-01 | A carved picture is another thing, with its own page (#98) |
| 7 | 2027-01-02 | Hidden things of DXF files and style sheets in other files are named; `!important` has its priority (#445) |
