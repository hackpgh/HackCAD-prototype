---
title: Tolerances and fits
---

# Tolerances and fits

How a size gets a tolerance or an ISO 286 fit, as the code on `main` is built (#85). It implements R-MACH-002 and R-MACH-003 on the screen
SCR-MACH-02, and the tolerance of a dimension in the properties of [a drawing sheet](drawings.md) (SCR-DRAW-01.E7).

## What a member can do

- The tool **Tolerance** takes a size: a click on a face, on the label of a dimension or on a row of the list **Size**. It also works on the dimensions of a sketch that is open.
- Four choices: **None**, **±** with one value, **Plus and minus** with two values, or **Limits** with the largest and smallest size. The
  panel always says what results, such as "21.95 to 22.05". Values may be formulas, which follow
  their parameters. Changing the choice says the same values another way.
- On a hole or a shaft, **Fit** lists nine pairs by what they do, from "Loose running · H11/c11" to "Heavy press · H7/s6", each with a line
  of plain words. For the chosen pair the panel draws a small picture of the gap and says the resulting limits. The single codes can be chosen too.
- A pair also says the smallest and largest gap, or how much larger than the hole the shaft is.
- Typing over the values of a fit makes them your own; **Back to H7** takes the fit again.
- When a circle is neither a hole nor a shaft yet, the panel asks which it is.
- A sheet shows `22 ±0.05`, `22 H7`, or two values one above the other, on the screen and in the PDF. Dimensions that come from the model bring
  their tolerance; those placed on the sheet can have one of their own.

A tolerance is said about the real part. It never changes the model: a bore of 22 mm with H7 stays 22 mm in the view and in exported shapes.

## How the parts fit together

```mermaid
flowchart TD
  data["data/fits/iso-286.json<br/><small>limits in micrometres, with source</small>"] --> table["core::tolerance, iso286.h<br/><small>limits of a code at a size</small>"]
  panel["ToleranceMode, TolerancePanel<br/><small>the tool in the Model workspace</small>"] -->|"set_tolerance"| step["tolerances of the step<br/><small>by field or rule</small>"]
  sheet["SheetTolerance<br/><small>properties of a sheet</small>"] -->|"set_sheet_tolerance"| own["tolerance of the sheet dimension"]
  table --> step
  step -->|"import from the model"| drawn["text of the dimension on the sheet"]
  own --> drawn
```

| File | What it does |
|---|---|
| `data/fits/iso-286.json` | The limits, with standard, edition, link, tables, day read, what they were compared with, and room for the person who signs |
| `src/core/tolerance/iso286.h` | Reads the table, finds the limits of a code at a size, the pairs with their use, gaps, and why a size has none |
| `src/core/tolerance/tolerance.h` | The four kinds of tolerance, what a size may measure, and the texts |
| `src/core/tolerance/commands.h` | `set_tolerance` and `set_sheet_tolerance` |
| `src/core/tolerance/views.cpp` | The views `tolerance` and `tolerance_sizes`, which the panel reads |
| `src/shell/tolerance_mode.h`, `tolerance_panel.h` | The tool and its panel |
| `src/shell/fit_list.h`, `fit_picture.h` | The list of fits and the pictures of their gaps |
| `src/shell/sheet_tolerance.h` | The same panel for a dimension on a sheet, and the button to the model |

### What is kept

The step that has the size keeps `tolerances`, by the name of the field (`diameter`) or of the dimension in the sketch. Limits are kept as their
distance from the size, so they move with it. A fit keeps only its code: when the size changes, its limits are looked up again. When the size
leaves the table, the code stays without limits and the panel gives the reason.

A size without a tolerance says why: a count, the size of a thread, a dimension that only measures, and a hole that follows the part that goes
in. An upper limit below the lower one is refused.

## Where the values come from

| Source | Use |
|---|---|
| [IS 919 (Part 2):1993](https://law.resource.org/pub/in/bis/S01/is.919.2.1993.pdf), the Indian edition, identical with ISO 286-2:1988, tables 6, 17, 18, 20 to 22, 24 to 26 and 28 | Every value was typed in from here, read on 2026-12-28 |
| [Tables of ANSI B4.2-1978 (R1994)](https://faculty.ksu.edu.sa/sites/default/files/fits_si_tables_ansi_b4.2-1978_r1994_1.pdf) | 1188 values compared, two differ: d9 at 1 mm reads 0.995 for 0.955, d9 at 12 mm reads 11.956 for 11.950. Both are misprints of that copy: its own fit columns and neighbouring rows agree with us |
| [kod5](https://www.kod5.com/k-tolerances-iso-286-2.html) and [Precision Smith](https://precisionsmith.com/resources/iso-fits-tolerance-chart/) | 88 and 99 pairs of limits compared, none differs |

Every zone is also exactly as wide as its grade allows. The table covers holes H7, H8, H9 and H11 and shafts c11, d9, f7, g6, h6, k6, n6, p6 and s6, for sizes **above 0 and
up to and including 120 mm**. A size on a border, such as 18 mm, belongs to the smaller range. Inch sizes are converted to millimetres for the lookup and
the limits shown with four decimals.

ISO 286-2:2010 has replaced the edition of 1988. It has to be bought and was not read, so whether it changed one of these values is not checked.
That a second person compares the table with a printed standard and signs it (R-MACH-003 TC-M1) is open.

## Known limits

- **A formula that becomes impossible gives no message.** When a parameter changes so that the upper value would be below the lower, the
  tolerance keeps its last possible values.
- **A formula typed for a dimension on a sheet** is worked out once and does not follow its parameters.
- **No holes K, M, N and P**, which need a further rule, no other codes, and nothing above 120 mm.
- **A dimension placed by hand** on an edge of a view measures the drawing and does not show the tolerance that the model has there. Bring the
  dimension in from the model for that.
- **Nothing was made and measured yet** with these limits.
- Threads are on the page [Holes and threads](holes.md), and finish marks and geometric tolerances on [Machined faces and geometric tolerances](machined-faces.md).

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-28 | The page: the tool Tolerance, fits, sheets and where the limits come from (#85) |
