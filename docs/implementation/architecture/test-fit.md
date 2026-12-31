---
title: Test fit and build order
---

# Test fit and build order

How HackCAD finds gaps and overlaps between the parts of a project, repairs them, and plays the order in which the parts go together, as the code on
`main` is built (#78). It implements R-WOOD-011 and R-WOOD-012, the work of A-WOOD-1 with A-REND-1 and A-UI-1, on the screen SCR-WOOD-04, and the message after a joint on SCR-WOOD-03 (S3, I5). The
joints it looks at are those of [Joinery](joinery.md), also when [Cabinet or Drawers](cabinets.md) made them.

## What a member can do

**See what does not fit.** Make a joint, or change a part later. If two parts stay apart or are in each other, the properties say "The joint does not
fit" with the largest place, such as `Gap 1/16 in · Shelf 2 in Left side`, and the view outlines it. Nothing has to be started for that. **Fix fit**
gives the part another length in one undoable step.

**Look at all places.** The tool **Test fit** lists every gap and overlap, the largest first. A click on one zooms to it. A gap has a solid amber
outline, an overlap a red one with hatching, and each has a label with its size.

**Rehearse the glue-up.** The same panel has the parts in the order in which they go together. The slider pulls them apart, **Play** puts them together
one a second, and the left and right arrows go one part at a time. A row can be dragged, or moved with Alt and an arrow key. A part that cannot go in at
its place in the list gets a warning that names the parts in its way. When the tool closes, the view is as it was.

## How the parts fit together

```mermaid
flowchart TD
  change["a change of the project"] --> test["fit_test: asks again,<br/><small>only the latest answer counts</small>"]
  test -->|"view test_fit, on another thread"| places["gaps of each joint, overlaps of each pair<br/><small>core/assembly/test_fit.cpp</small>"]
  places --> notice["message and outline<br/><small>fit_notice</small>"]
  places --> panel["list in the tool<br/><small>test_fit_mode, test_fit_panel</small>"]
  notice -->|"fix_fit"| fix["another length for the part<br/><small>core/assembly/fix_fit.cpp</small>"]
  panel -->|"fix_fit"| fix
  panel -->|"view build_order"| order["order, direction, what is in the way<br/><small>core/assembly/build_order.cpp</small>"]
  order --> apart["moved copies in the view<br/><small>exploded_view</small>"]
  panel -->|"set_build_order"| kept["the member's order, kept in the project"]
```

| File | What it does |
|---|---|
| `src/core/assembly/scene.h` | The parts as they stand after all steps, with their triangles and boxes, and the joints between them |
| `src/core/assembly/test_fit.h` | Every gap and overlap with its size and its box |
| `src/core/assembly/fix_fit.cpp` | The command `fix_fit`: finds what sets the length of a part, and changes it |
| `src/core/assembly/build_order.h` | The proposed order, the way each part goes in, what blocks it, and the command `set_build_order` |
| `src/shell/fit_test.h` | Runs the test after every change of a project with joints, beside the window |
| `src/shell/fit_places.h` | The outlines and labels in the view, and the card with Fix fit and Show |
| `src/shell/fit_notice.h` | What a new or changed joint left open, while other tools are open |
| `src/shell/exploded_view.h` | Pulls copies of the bodies apart and moves them, as the stand-in of the view; the model knows nothing of it. [Explode](assembly-explode.md) of the assembly uses it too |
| `src/shell/explode_controls.h` | The slider and the list of the build order, shared with it |

## What counts as a gap or an overlap

A joint is measured from face to face, and the fit gap that the joint was given is taken off. From 0.010 in on, what is left is a gap. If a joint
cannot be made because its parts do not meet, the test looks where their faces are opposite each other. Up to 2 in this is told as a gap; parts
further apart are no longer joined, and the joint itself says so.

Two bodies overlap when they share a volume more than 0.001 in deep, whether they have a joint or not. The boxes are compared first, so only parts that
are near each other cost time. The hardware of a joint, and a library part in the hole that was cut for it, are made to be in the wood and are left
out. References and other bought bodies are checked.

What two bodies share is worked out from their exact shapes. The gaps are measured between the triangles of the faces, which is exact for the flat
faces that all joints have.

## Fix fit finds the length by trying

A length can be an extrusion, a dimension in a sketch or the place where a part starts. The command changes each size of the steps before the part's
first joint and keeps the one that moves its ends apart and leaves its other sides alone. If the drawing has no such size, the end is moved with a push-pull
before the first joint. A length that a parameter sets is not touched, and the refusal names the parameter. The same goes for a panel of a cabinet:
change it in the cabinet.

## The order

It begins with the part that has the most joints. Then the earliest joint that has one of its parts in place brings the other one. A part without such
a joint comes last. Bought parts are in the list; references and the screws of a joint are not. Each part leaves the way its joint opens. A part
without a joint leaves along the axis on which it lies farthest out.

To find what is in the way, the triangles of a part are moved along its way out and compared with the parts already there. Round parts are not
exact as triangles, so they get a little more room. The proposal does not avoid
a blocked step: it says which parts are in the way, and the member decides.

## Tests

`tests/core/test_fit_test.cpp` and `tests/core/build_order_test.cpp` have a case for each test case of the requirements that the core can answer.
`tests/shell/viewport_test_fit_test.cpp` drives the tool, the message, the play and the keys at 100 % and at 200 %. It also has the pictures of the
[history](history.md) come after the slider was moved: on a busy computer they did, and put the parts back together in the view while the slider
stood in the middle (#368). The screens are compared with
their clauses by `tests/shell/screens/`, in the states that `built.json` lists.

**Time.** The test of 50 parts with 60 joints, after a change of one joint, took 0.13 s: one measurement of the core alone, optimized build, Apple
silicon, 2026-12-27, with the shapes of unchanged steps already worked out. The limit is 2 s; the test gives a slow computer more time in
proportion.

## Known limits

- **Print order** prints nothing by itself: it opens the [plan set](plans.md) with the exploded sheet ticked, which numbers the parts in this order.
- **A bought screw put in without a pilot hole** counts as an overlap, although it would cut its own way into the wood.
- **Only straight ways in.** A part that has to be tilted or turned to go in gets the warning.
- **The proposed order can be blocked**, and no button brings it back after a change; Undo does.
- **What was open when a project was opened** is not announced; it is in the list of the tool.
- **Narrow windows:** when the properties are folded away, the message with Fix fit waits there, and only the outline with its size stands in the view.
  With the panel open, the view does not make room for it, so parts that are pulled apart can lie behind it.
- **At most 12 places** get a label in the view; all of them are outlined.
- **Nothing tests without a joint.** In a project without joints the tool asks to join two parts first, also when two parts overlap.
- **Reasons stay in English**, as with [Joinery](joinery.md#known-limits).
- **Not tried in the shop:** nobody has glued anything up in an order from this tool yet.
- **Queued:** tests for clauses that none covers (#375) and the hint row that the open panel covers at 200 % (#377).

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-27 | The page: test fit, its repair, and the build order (#78) |
| 2 | 2026-12-27 | Queued work named (audit, #371) |
| 3 | 2026-12-27 | The message is placed by the function that places the other woodworking lines (refactor, #374) |
| 4 | 2026-12-28 | **Print order** opens the [plan set](plans.md) (#82) |
| 5 | 2026-12-28 | Parts stay apart when the pictures of the history come late (#368) |
| 6 | 2026-12-30 | The slider, the order and the exploded view are shared with the assembly (#104) |
