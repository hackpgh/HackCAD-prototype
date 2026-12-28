---
title: Turning profile and template
---

# Turning profile and template

How a member draws half the outline of a turned part, turns its square blank to it and prints a full-size template for the lathe, as the code on
`main` is built (#79). It implements R-WOOD-013 and R-WOOD-014, the work of A-WOOD-1 with A-SKT-1 and A-UI-1, on the screens SCR-WOOD-06 and
DLG-WOOD-02. The blank is a part [cut from a stock](stock-cuts.md).

## What a member can do

**Draw half the outline.** With the tool **Turning profile**, or with Sketch ▸ Turning profile in the menu of a face of a square blank, a sketch opens
on the plane through the middle of the blank. Its centre line stays where it is. Lines and arcs on one side of it are the outline; the other half
appears dashed. A size from the centre line is a diameter, and after it the label asks for the distance from the top.

**See what is wrong before turning.** A diameter larger than the blank, an outline that crosses the centre line and one that is not closed are marked in
the view and told in the right panel. Until they are repaired, **Revolve leg** is not available.

**Turn it and keep the top square.** With a distance in **Keep square above**, the blank stays square above that station and is round below. The part is
still cut from its blank, so the cut list has the size of the blank. The step opens the sketch again, and the outline can be changed at any time.

**Print a template.** While the project has a turned part, the Drawing toolbar shows **Turning template**: the part at full size over Letter or Tabloid
pages, with numbered stations, their table, marks for taping and a check square. It can be printed or saved as a PDF.

## How the parts fit together

```mermaid
flowchart TD
  face["a face of a square blank"] -->|"start_turning"| sketch["sketch on the plane through the axis,<br/>with a fixed centre line"]
  sketch -->|"view turning"| check["what is wrong, and the stations<br/><small>core/turning/profile.cpp</small>"]
  check --> ghost["other half and marks in the view<br/><small>turning_picture</small>"]
  check --> panel["the section in the right panel<br/><small>turning_panel, sketch_turning</small>"]
  panel -->|"add_turning, edit_turning"| step["the step that turns the blank<br/><small>core/eval/model_turning.cpp</small>"]
  step -->|"view turning_template, on another thread"| pages["what lies where on each page, in mm<br/><small>core/turning/template.cpp</small>"]
  pages --> painter["one painter<br/><small>turning_template_drawing</small>"]
  painter --> preview["preview"]
  painter --> pdf["PDF"]
  painter --> printer["printer"]
```

| File | What it does |
|---|---|
| `src/core/turning/commands.cpp` | The commands `start_turning`, `add_turning` and `edit_turning` |
| `src/core/turning/profile.h` | What is wrong with an outline, and the diameters along it |
| `src/core/turning/template.h` | Divides the drawing over pages and places marks, numbers, table and check square |
| `src/core/eval/model_turning.h` | The plane of the sketch, and the step that makes the turned body |
| `src/shell/turning_mode.h` | The tool: a click on a face of a square blank |
| `src/shell/sketch_turning.h`, `turning_panel.h`, `turning_picture.h` | What an open profile adds to the [sketch](sketch-drawing.md): the section in the panel, the other half and the marks |
| `src/shell/turning_template_dialog.h`, `turning_template_drawing.h` | The dialog DLG-WOOD-02, and the drawing of a page |
| `src/shell/page_preview.h`, `file_saving.h` | The preview and the saving that the dialog shares with the [PDF of drawing sheets](drawings.md) |
| `src/shell/page_printing.h` | The print window of the system, with Qt Print Support |

## The plane and the stations

0,0 of the sketch is the middle of the top end of the blank. The centre line runs down from there, so a distance from the top is the way along the line,
and a radius is the way out from it. The plane follows the blank: when the blank changes, the sketch goes with it. A sketch is a turning profile
because it lies on this plane; nothing else marks it.

## How the body is made

The outline is turned once around the centre line, and what the turned shape shares with the blank is kept. When a square top is asked for, the part
above the station is the blank itself. If the outline is changed later so that it is wrong, the step shows why and the last good steps stay.

## One drawing for screen, file and paper

The core gives lines, arcs and places in millimetres of the page, and one painter draws them. The preview, the PDF and the printer therefore cannot differ.
Pages lie across. Each has a margin of 1/2 in, and shows 1/2 in of the page before it, with crosses at the same places on both. Every page has the check square:
1 in, or 25 mm in a project in millimetres.

The scale is right only when the printer does not shrink the page. A reminder to choose **Actual size** comes before the print window every time, and tells to
measure the square.

## Tests

`tests/core/turning_test.cpp` measures the shape, the messages and the division over pages. `tests/shell/viewport_turning_test.cpp` draws a leg in the
window, at 100 % and at 200 %. `tests/shell/turning_template_test.cpp` reads the PDF back: the size of the pages, the length of the leg over both pages and the
check square; and checks the reminder with a stand-in for the printer. The screens are compared with their clauses by `tests/shell/screens/`.

## Known limits

- **Not printed on paper and not tried at a lathe.** Lengths were measured in the PDF only (R-WOOD-014 TC-M1 is open).
- **Slight tapers need Alt.** A line within 3° of the centre line's direction becomes parallel to it, as in every sketch. The hint says so.
- **Lines and arcs only.** Ellipses and splines cannot be turned.
- **Letter and Tabloid only**, also in a project in millimetres; there is no A4 or A3.
- **A part too thick for the paper** gets no template on that paper; Tabloid is offered instead of Letter.
- **Only the turning is drawn**, not cuts made after it, such as mortises.
- **On Linux** the build with the libraries from vcpkg has no support for printers (CUPS), so only the PDF can be used there.
- **Small window at 200 %:** the template dialog scrolls.
- **Reasons stay in English**, as with [Joinery](joinery.md#known-limits).

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-27 | The page: turning profile, turned part and template (#79) |
| 2 | 2026-12-27 | The [cut list](cut-list.md) exists; the file that saves PDFs has a new name (#81) |
| 3 | 2026-12-28 | The [plan set](plans.md) tiles its templates in the same way (#82) |
