---
title: Dimensions of a sketch
---

# Dimensions of a sketch

How the one Dimension tool finds out which size somebody means, how a size is typed on its label, how it is drawn, and what its menu does. It realizes part of
A-SOLV-1 and A-UI-1, implements R-SKT-028 to R-SKT-033 and R-SKT-049, and builds SCR-SKETCH-04 (E5, E6 and I4 since #25, S6, S7 and I7 since #239).
How a size clashes, is listed and is marked as a rule is on [Rules of a sketch](sketch-rules.md); names and formulas are on [Parameters and formulas](parameters.md).

## From the clicks to a size

```mermaid
flowchart TD
  clicks["What was clicked, where the pointer is,<br/>A, L or a right-click"] --> tool["SketchDimension<br/><small>SCR-SKETCH-04</small>"]
  tool -->|"each move: view sketch_dimension"| core["offered()<br/><small>the kind, its value, all four angles, centre lines;<br/>or a hint what to click</small>"]
  core --> ghost["Ghost and hint bar"]
  ghost -->|"click, Enter"| field["ValueInPlace<br/><small>the ValueField on the label</small>"]
  field -->|"SketchRules::add()"| rule["add_rule"]
  rule -->|"holds"| step["One undo step, the tool stays on"]
  rule -->|"clashes"| card["DLG-SKETCH-03"]
```

The tool decides nothing itself. It sends what was clicked to the core and draws the answer, so a script gets the same size from the same picks. Nothing changes in the document before the value is used.

| File | What it does |
|---|---|
| `src/core/sketch/dimensions.h` | `offered()`: what some picks give. `angles()`: the four at two lines. `measure_of()`: where a size measures. `slot_of()`, `add_middle()`: slots and their centre lines |
| `src/core/sketch/dimension_commands.h` | The commands `place_label` and `restate_rule`; the views `sketch_dimension`, `dimensions` of `sketch`, and `flips` of `sketch_rules` |
| `src/shell/sketch_dimension.h` | `SketchDimension`: the tool |
| `src/shell/value_in_place.h` | `ValueInPlace`: the field on a label, one for the whole view, for the tool and for the labels |
| `src/shell/dimension_lines.h` | `drawDimension()`: lines and arrows. `labelPlace()` and `DimensionRoom`: where a label stands |
| `src/shell/sketch_sizes.h` | `SketchSizes`: a placed size: double-click, drag, menu, keys |

## Which size it is

| Clicked | Size |
|---|---|
| A line, or two points | Length or distance; with the pointer above or below the box around it the width, left or right of it the height |
| A line, then A | Angle to the horizontal |
| A circle; an arc | Diameter; radius. A right-click changes to the other |
| An arc, then L | Length of the arc |
| An ellipse | The long or the short diameter, by the pointer |
| A point and a line, two parallel lines | The shortest distance |
| Two other lines | One of [four angles](#angles) |
| A round shape and something else | From its centre |
| A point or a line, and the [origin mark](sketches.md#the-origin), in any order | The distance from the origin, or the width or height, by the pointer |
| Two that have nothing in common | None; the hint bar says what to click instead |

What was selected before the tool starts counts as clicked. Right after a click the tool is ready for the next size. Esc goes back by one step: the field, the clicks, the tool.

### Angles

An angle always runs counter-clockwise from its first line to its second. `turned` says which of the lines are taken from their end to their start (1, 2 or 3 for both), and that tells the four angles at one
corner apart. So the value can go through 180° and the dimension stays on its side, between 0° and 360°. `angles()` gives all four, the pointer chooses by the sector it is in.

`restate_rule` with `flip` changes to another of them. The geometry stays, as only `turned`, the order and the value change. A formula is kept in what it says: `bend` becomes `180° - (bend)`.

### Slots

A distance to a straight side of a slot goes to its centre line. A rectangle that reaches from one edge of its face to the opposite one is a slot too; `slot_of()` gets the size of the face for it.
If there is no centre line yet, `add_middle()` draws one as construction geometry with the rules that keep it in the middle, in the same undo step. Ctrl (⌘ on a Mac) within 4 px of the side, or a side that was selected before, gives the side itself.

While a rectangle is drawn across a face, its fields are the width and then the distance from the nearest edge to its centre line. The shell sees that it goes across and sends `across` with `draw_shape`. The edge of the face is projected only when that distance is typed.

## Typing on the label

`ValueInPlace` is a `ValueField` with the name of the size above it, in a window of its own over the view, centred on the label and moved when the camera moves.

| What somebody does | What happens |
|---|---|
| Enter or Tab | Uses the value. After placing, Enter alone takes the present one |
| Esc | Leaves all as it was; a size that was just placed is not made |
| A press beside it | Uses the value, then does what the press does. A wrong value keeps the field, which says why |
| Types before the field has the keys | The view hands them over with `take()`, so sizes that are typed quickly one after another all arrive |

Enter never ends the sketch while the field is open: `SketchMode::enter()` asks the field first. The size is in the document at once and does not wait for the [rebuild](rebuilding.md).

## Driving and measuring

- A size that measures has `driving: false`. `measure()` gives it its value after each solve, also in each step of a drag.
- **Make driving** is the same as a new rule: it can clash, and the card opens. **Make reference** always works.
- A new size that the others give already is kept as a reference in brackets, and the hint bar says so.
- When a trim cuts the line of a driving size, the size goes. A reference stays and measures what is left.

## Never the same size twice

R-SKT-049 (#239): the tool knows before the click whether the size it would place is there already, or decided by the others, so placing a size never opens the conflict card.

- **There already.** `sketch::sized_already()` looks for a rule with a value of the same type on the same items, in any order (each item with its point); a radius and a diameter count as one kind, and a distance from the origin is the same only from the same point (`base_of()`), and of an angle only the two lines count, as each of the four angles is between them. The view `sketch_dimension` then answers `"there": <rule>` and a sentence in `"says"` ("Line 1 already has a size, 105. Click to change it"). `SketchDimension` draws no ghost, lights that rule (`showThere()`, as a hover does) and on the placing click asks `SketchRules::sizeWanted`, which `SketchSizes` answers by opening the field on the label: `change()`, the same as a double-click, so a reference says it is measured.
- **Decided by the others.** `sketch::in_force()` adds the candidate to a copy and compares the degrees of freedom (`sketch::freedoms()`, the rank of the solver's equations by QR in `sketch::gcs::Model::gradients()`): when none goes, the value is decided. The view then answers `"measure": true`, the offer's rule is not driving, and the hint is "The other sizes give 105 already, so this one would only measure". The ghost is drawn grey in brackets (`SketchSign::measured`, a grey fill), and the click adds the reference without opening the field.
- **The card** stays for a typed value the shape cannot take, a rule added later, Make driving and a changed parameter.
- The first click on a shape still picks it; the light and the hint come while the mouse chooses the kind. `SketchMarks::hover()` leaves a light it did not set, so the tool's light stays while the pointer moves.

## Drawing

| State | Label | Colour |
|---|---|---|
| Typed number | `60` | Ink |
| From parameters | `t = 4 mm`, `width / 2 = 52.5 mm` | Purple |
| Measured | `(42.5)` | Grey |
| Clash | With a triangle | Red |

- **Lines.** Extension lines begin 3 px off the shape and go 6 px past the line. Arrows stand outside when there are less than 40 px between them. All measures are px of the interface and follow its scale.
- **Place.** A label that nobody moved stands outside all shapes, the first line 28 px away and the next ones 22 px. `DimensionRoom` knows the outlines, the labels and the lines that are there; the first free place is taken. If none is free of lines and outlines, the first that covers no other label; if there is none either, the first.
- **Moved labels** keep their place beside what they measure, as `label` of the rule, so they go along when the shape changes. `place_label` is the command; it takes no solve and changes nothing else.
- The controls of the view lie above the labels, as their own windows do.
- **Pieces.** `piecesOf()` in `dimension_lines.cpp` gives the lines, dashes and arrows of one size; drawing and tests use the same. A radius has a centre mark, two dashed lines from the centre to the ends of its arc (when the arc is less than a full turn) and a leader through the arc; a diameter a leader through the centre. `besideLine()` puts the label of an upright size beside its line, half its width and 4 px clear, on the far side from the shape; the ghost uses it too.
- **Quiet lines.** The lines are drawn 1 px wide in `sketchDefined` at 70 % opacity, thinner than the sketch's own lines (R-SKT-032 C9).
- **Where a click finds a label.** `SketchMarks` lays out the boxes of the labels and glyphs when the view is drawn. `find()` and `covers()` lay them out again first when the camera, the size of the view, the interface scale or the device pixels changed since (`keepUp()`), so a click that comes before the next picture, as after a turn of the camera on a slow machine, finds a label where it is now; a click beside the place where a label was drawn still picks the shape for the Dimension tool (#270).

## Two styles

R-SKT-033: the same sizes are labelled in two ways, and only the words differ, so switching moves nothing and changes nothing in the project.

| | Guided | Standard |
|---|---|---|
| A size | A pill, `r_corner = R12 mm` | Text on a 3 px white halo, `R12` (`SketchSign::drafted`) |
| An equal group | The size once, its letter in a ring at the centre of its arc, `= A` on each other member | `2X R12`, nothing on the others |
| Hover | Group size and tags light together | The popup gives the whole formula, `r_side = R8 mm` |

- **Groups.** `SketchMarks::findGroups()` takes the sets of equal rules that the core joins in its rows (chained equal rules between two items each make one set), and the one size among the members of a set; `groupOf()` gives the group of a size or a tag. `toneOf()` lights the size and its tags when either is lit, and the list of rules lights through the same `lit()`.
- **The setting.** `Settings::dimensionStyle()` is per member, under `dimensionStyle`; until it is set it follows `isGuided()` (C6), and it signals `dimensionStyleChanged()`. `StyleToggle` (`mark_toggle.cpp`, `SCR-SKETCH-04.E6`) is two small buttons in the hint bar after the switch of the marks, shown while a sketch is open; `SketchPart` hands the setting to `SketchMarks::setStyle()`.
- **Drawings and exports.** `SketchMarks::labels(style)` gives the labels of either style without changing the view; `drawingLabels()` gives the Standard ones, which every drawing sheet and export is to use (C9). None exists yet.

## Keyboard

D switches the tool on. With labels: Tab and Shift+Tab go from one to the next in reading order, F2 types, Alt with an arrow key moves the label, the menu key or Shift+F10 opens the menu, Delete removes the size. Each label announces itself, as in `Width, 105 millimetres, from parameter height`.

## Measured

200 sizes, release build on an Apple M5 Pro: the places of all labels 0.35 ms, one move of the pointer with the tool 0.13 ms, placing one more 34 ms. `twoHundredSizes` prints these and checks counts: no move of the pointer reads the rules or changes the project, and placing one changes it once.

## Tests

| Test | What it checks |
|---|---|
| `sketch_dimension.*` in `tests/core/sketch_dimension_test.cpp` | Every kind from its picks, the hints, four angles, flips, formulas that are restated, slots, references, the kept place, trim |
| `sketch_dimension.what_the_others_decide_already`, `sketch_dimension.a_size_is_offered_once` | R-SKT-049 TC-3: a decided rectangle bottom and triangle angle, a free length, the sketch unchanged, 200 entities in time; the same kind found in any order |
| `viewport_dimension_once_test`, partly also at 200 % | R-SKT-049 TC-1, TC-2 and TC-4: the size that is there lit and opened, the reference ghost and its click, the card for a typed 80 on a triangle |
| `viewport_dimension_test`, also at 200 % | The tool and the labels in the window: clicks, keys, field, menu, drag, clash, projected edges, the time with 200 sizes; the note of a size the others give, "The other sizes give (4.964 in) already, so it only measures" (#191). Needs a graphics device, no display |
| `dimension_styles_test`, partly also at 200 % | R-SKT-032 TC-1 to TC-5 and R-SKT-033 TC-1 to TC-5: tiers and extension lines, level text, radius, diameter and angle, a case of twenty sizes at three zooms without overlaps, a dragged label and the quiet looks; both styles, nothing moving, the setting per member, the group lit together, Standard for drawings |
| `viewport_marks_zoom_test` `aClickFindsTheMarkWhereItIsNow` | A label is found where the camera has it now, before the view is drawn again (#270) |
| `screens_test` | SCR-SKETCH-04 while pointing, with four angles, and with a placed size |
| `dimension_pictures` | No test. With `HACKCAD_DIMENSION_PICTURES` set to a folder it saves pictures of every kind of size there |

## Known limits

- **Removing a size** leaves the centre line that was drawn for it.
- **An angle from a parameter:** a change of the parameter to more than 360° is not refused in words.
- **Two parallel lines:** the distance holds one line to a point of the other. It does not keep them parallel; that takes a rule.
- **A slot across a face** follows the face only when its distance was typed.
- **Four angles** can cover labels that are there already while one is being placed.
- **A moved label** has no entry in the menu to go back to its own place; undo does it, and `place_label` without `at`.
- **The distance of an offset** cannot become a reference, as nothing measures it.
- **Nothing takes `drawingLabels()` yet** (R-SKT-033 C9): [drawing sheets](drawings.md) are drawn from the bodies, not from the labels of sketches.
- **One sketch is open at a time,** so "every open sketch" (R-SKT-033 C4) is the open one and those opened afterwards.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-30 | Drawings exist; what still does not take the labels of a sketch (audit, #402) |
