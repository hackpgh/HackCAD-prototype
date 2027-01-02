---
title: Explode and interference
---

# Explode and interference

How the placed parts are pulled apart in the view, and how the program finds parts that are in each other, as the code on `main` is built (#104). It implements
R-ASM-008 and R-ASM-009 on the screen SCR-ASM-02, for the [assembly](assembly.md). The test fit of woodworking uses the same exploded view and the same
build order for the parts in Model ([Test fit](test-fit.md)).

## What a member can do

- **Explode** in the toolbar of Assembly opens a panel. The slider pulls the parts apart, the last one on first, and puts them together again. **Space**
  plays it, or lets it run back, while the panel is open.
- The list below it is the build order. A row is dragged to another place, or moved with Alt and an arrow key. A sub-assembly is one step; opened, its parts have
  steps of their own.
- **Interference** opens the same panel at the check. **Check** looks at all placed parts and lists those that are in each other, with both names and the volume. What
  they share is red in the view, and a click on a card goes there. While nothing is placed, the parts are checked as they stand in Model.
- What is made to be in each other stands apart from the clashes, each with what it is: "Press fit of Hole 1", "Screw in the thread of Hole 1", "Insert melted into Hole 1".
- The tightest gap says which two parts come closest without touching.
- The check looks at the positions as shown, or with all sliding joints open or closed, and at reference bodies such as a travel envelope unless that is switched off.
- One panel is open at a time. Joint, Links and a motor close this one: a check stops and the parts are together again. Opening this one ends a motor that runs, and its
  parts go back to where they stood before the run.
- The window can be used while a check runs, and **Stop** ends it. After a change the result stays, marked as out of date.

## How the parts fit together

```mermaid
flowchart TD
  order["View build_order, of the assembly"] --> controls["ExplodeControls<br/><small>slider and list, also in the test fit</small>"]
  controls --> apart["ExplodedView<br/><small>moved copies in the view</small>"]
  model["Copy of the project"] --> placed["placed_parts<br/><small>every body where it stands</small>"]
  placed --> check["interference<br/><small>beside the window</small>"]
  meant["MeantOverlaps<br/><small>fits, threads, inserts</small>"] --> check
  check --> panel["ExplodePanel: clashes, meant, tightest gap"]
  check --> marks["Red marks in the view"]
```

| File | What it does |
|---|---|
| `src/core/assembly/build_order.h` | The order and the way out of each part, for the parts in Model and for what is placed; the command `set_build_order` keeps an order of a member |
| `src/core/assembly/placed_parts.h` | Every body of the assembly with where it stands |
| `src/core/assembly/interference.h` | The check, and the key that tells whether its result is out of date |
| `src/core/assembly/meant.h` | Which overlaps are meant, and why |
| `src/shell/explode_mode.h`, `explode_panel.h` | The panel, Space, the marks; on closing, `give_back_view.h` (`giveBackView()`, shared with the motion panel) takes the view back and gives back the properties (#463) |
| `src/shell/explode_controls.h`, `exploded_view.h` | The slider, the list and the moved copies, shared with the test fit |
| `src/shell/interference_check.h` | Runs the check beside the window |

## How the check decides

1. Two bodies whose boxes are apart cannot share volume. For the others the kernel measures the gap; only when they touch does it work out what they share.
2. Less than 0.001 mm³ is nothing: parts that only touch are not reported (R-ASM-009 C2).
3. An overlap is **meant** when a step or a library part of one of the two gives a reason, and it goes no deeper than that reason allows. A pin that is 0.1 mm too large in a
   hole with a press fit is meant; the same pin pushed 2 mm into a wall is a clash.
4. A pair that stands the same way to each other more than once is worked out once.
5. Hidden parts are checked too: a cover that is hidden to look inside is still there. In the exploded view and in the build order they are left out.
6. A body that could not be built, or a pair that the kernel could not compare, is named with the reason. Without it "0 overlaps" would say too much.

With **all sliding joints open** (or closed) the solver brings each joint to its limit. Joints that a [link](assembly-links.md) ties together are brought there as one: the first
of them in the list of joints is driven, the others go along, and the first limit of any of them stops all. Two carriages on one belt that go opposite ways are therefore never both open; the
one that is not at its end is named under "Did not reach the end of its joint". A changed link makes the result out of date.

The check works on a copy of the project. The exploded view changes nothing in the project either: only what is drawn moves, and closing the panel puts the view back.
A drag of a part whose rebuild is still waiting starts no check and reads no shape; the result is only compared by its key.

## Measured

`interference.five_hundred_parts_in_time` checks 500 placed parts of 20 kinds. It took 1.06 s and 2.13 s in two runs on a shared Apple M5 Pro with a RelWithDebInfo build;
R-ASM-009 C9 allows 30 s. Many pairs in it stand the same way to each other. 500 parts that are all different, and the minimum hardware, were not measured.

## Limits

- A check looks at positions that stand still. It does not find a clash in the middle of a movement; [motion studies](motion-studies.md) do.
- An overlap of more than 3,000 triangles is listed, but not drawn in red.
- A joint that cannot reach its end is named, and the check goes on with where it got to. The message does not say whether a link or another part held it.
- The way out of a part is a straight line, along its joint or a face.
- Order and slider are not printed. The exploded sheet of the [plan set](plans.md) shows the parts in Model.

## Tests

| What | Where |
|---|---|
| R-ASM-008 C1, C3, C7 | `tests/core/placed_order_test.cpp` |
| R-ASM-009 C1 to C6, C8, C9 | `tests/core/interference_test.cpp` |
| The panel, Space, Stop, out of date | `tests/shell/assembly_explode_test.cpp` |
| A motor or a link beside the exploded view and the check | `tests/shell/assembly_links_test.cpp` |
| The screen against its design | `tests/shell/screens/asm_explode.cpp` |

## Revision history

| Version | Date | Change |
|---|---|---|
| 3 | 2027-01-01 | What two bodies share is worked out in `meetings.cpp`, which motion studies ask too (#111) |
| 2 | 2026-12-30 | Links and motors beside the exploded view, and linked joints when all are open or closed (#104, #108) |
| 1 | 2026-12-30 | The page: Explode and interference of the assembly (#104) |
| 2 | 2027-01-02 | `give_back_view.h`: what Explode and Motion do with the view when they close; nothing visible changed (refactor, #463) |
