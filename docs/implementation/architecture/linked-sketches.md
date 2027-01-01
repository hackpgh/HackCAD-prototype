---
title: Linked and interface sketches
---

# Linked and interface sketches

How one drawing serves several parts, as the code is built (#106). It implements R-SKT-043 and R-SKT-044, linked copies of a sketch (SCR-SKETCH-06, SCR-SKETCH-07), and R-SKT-045, one sketch for both sides
of a join (SCR-SKETCH-08). Independent copies are on [The Sketches panel and copies of a sketch](sketch-copies.md).

## What a member can do

**Linked copies.** Choose a card in the Sketches panel, then **Use here ▸ Linked**, and place it like a copy. The new sketch shows the lines of its source and follows every change of them.

- A chip beside the chosen sketch says "Linked · Hole pattern in Plate"; the model tree and the History show a small chain. A click on it goes to the source, a double-click on the sketch opens the source.
- The lines cannot be changed in the linked sketch. Its place can: **Place again…** in its right-click menu moves, turns and mirrors it.
- While the source is open, "Changes affect 3 parts" stands over the view.
- **Unlink** makes it a sketch of its own that looks the same. Whatever is built on it stays.
- Deleting a source asks first, with the names of the parts. **Unlink all and delete** leaves each of them an ordinary sketch; one undo brings the source and the links back. The same question comes when a part is deleted that holds a source, and when an interface sketch that others are linked to would go with its joint, or with a part of the joint in the assembly.
- When the source has no valid shape, the linked sketches keep their last one and their chain turns red, with the reason.
- A linked sketch can be the source of another one.

**Interface sketch.** Right-click a joint in Assembly ▸ **Interface sketch**, and draw a dovetail, a pin or a lip where the two parts meet. The panel beside it says which part **adds** the shape and which one it is **cut** from, with
arrows to swap them, the fit with its number per side, and one depth. OK or Finish sketch makes a step in each part, both named after the joint. A later change of the sketch, the depth or the fit changes both.

## How it fits together

```mermaid
flowchart TD
  source["Source sketch"] -->|"follow_links() after every command"| instance["Instances<br/><small>linkedTo, placement</small>"]
  instance --> steps["Steps built on them"]
  loop["history::Chain<br/><small>what is built from what</small>"] -->|"refuses a loop, with the chain in words"| instance
  joint["Joint"] --> sketch["Interface sketch<br/><small>attached to the joint</small>"]
  sketch --> main["interface step, still part<br/><small>has the settings</small>"]
  sketch --> other["interface step, moving part<br/><small>reads them there</small>"]
  loop --> joint
```

| File | What it does |
|---|---|
| `src/core/attach/links.h` | What an instance is, following, unlinking, the refusal of edits in one |
| `src/core/attach/placed_copy.h` | What a copy and an instance share: anchor, placement, sizes |
| `src/core/history/chain.h` | What each step is built from, also in other parts, and the loops |
| `src/core/assembly/interfaces.h`, `interface_commands.h`, `interface_views.h` | The plane where two parts meet, the sketch and the steps of a joint, their commands and the view `interface` |
| `src/core/eval/model_interfaces.h` | The shape and its cut |
| `src/shell/sketch_links.h` | Chip, menu entries, the banner, the question before a source goes |
| `src/shell/interface_mode.h`, `interface_panel.h` | The interface sketch in the window |

## Following

An instance is an ordinary sketch feature with `linkedTo` beside its `placement`. Its shapes are the source's, moved, **with the source's IDs**, so faces and edges built from it keep their lasting names when the source changes.
`follow_links()` runs after every command: it makes those instances anew whose source or placement changed, in the order of the links. As everything else sees a changed sketch, the rebuild touches the steps on it and nothing
else, and the change with all its instances is one step of undo. It runs a second time when a joint went, as its interface sketch goes after the first. An instance has no formulas of its own; sizes and tolerances are read through the link.

A file of an earlier version has no `linkedTo` and opens as it was.

## Loops

A loop is a sketch that would be built from itself. `Chain` knows what each step is built from: the sketches, faces and edges that it names, the steps before it on its body, bodies of other parts as they are when finished, the
source of a link, and for an interface the faces of its joint.

- In the Sketches panel, Use here ▸ Linked is grey with the reason when the source is built from the part that would get it.
- Every other command is checked afterwards: a new attachment, a projected edge, a joint moved to another face, another order of the steps. A loop that it closes refuses it with the chain in words, "Sketch 4 is built from Sketch 2, and that from
  Extrude 1 in Plate".
- No parameter in HackCAD takes its value from a shape, so there is no loop through parameters.

## Shape and cut

The sketch lies on the face of the still part that the joint holds, with its 0,0 in the middle, and is stored as attached to the joint. If the joint moves to another face, the sketch goes along.

The cut is the shape made larger by the gap on every side, and deeper by the gap. The gap is that of the chosen [fit](fits.md) for the part that is cut, from its printer or machine, or a typed number. A press fit makes the cut
smaller by half its overlap on each side.

Both halves are tried in the preview. When one is impossible, for example "The cut goes through Back half, which is only 2 mm thick", nothing is added.

The three belong together: with the joint go its sketch and both steps, with the sketch the steps, with one step the other.

## Limits

- **In the view of Model the parts stand where each was drawn**, not where the joint puts them. The preview of the cut is therefore seen at the other part's own place. Assembly shows them together.
- Two copies of the same part cannot get an interface sketch: both would gain and lose the shape. HackCAD says so.
- The two parts need flat faces that lie against each other. Movements of the joint are not looked at: the shape is cut for the position at 0.
- The extra depth of the cut is an assumption of our own, without a source.
- A linked copy cannot be scaled, and shows the whole source, not a part of it.
- Only the window asks before a source is deleted. A command from outside it, such as `delete_part`, unlinks the copies without a question.
- Tests cover neither an interface sketch inside a nested sub-assembly nor a part with an interface step that is placed several times.
- Nothing was tried by hand, and no such join was printed or machined.

## Tests

| What | Where |
|---|---|
| R-SKT-043 and R-SKT-044 in the core: following, unlinking, deleting, saving, loops, copies and sub-assemblies; changes at random there and back | `tests/core/sketch_link_test.cpp` |
| R-SKT-045 in the core: volumes, gap, swap, fits, a turned part, loops through a joint, saving; changes at random there and back | `tests/core/interface_test.cpp` |
| Chip, menu, placing, banner, questions and the grey entry in the window | `tests/shell/sketch_link_test.cpp` |
| The named fits, what does not fit, Finish and Cancel in the window | `tests/shell/interface_sketch_test.cpp` |
| The wording of SCR-SKETCH-07 and SCR-SKETCH-08 | `tests/shell/screens/sketch_linked.cpp`, `sketch_interface.cpp` |

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-31 | First version (#106) |
