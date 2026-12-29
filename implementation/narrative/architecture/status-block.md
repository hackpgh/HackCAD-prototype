---
title: The status block
---

# The status block

The pill in the lower-right corner of the 3D view and the list it opens, as the code on `main` is built (#63, #107). It implements R-VIEW-005 on the
screen SCR-SHELL-08 (E1 to E3 and E5), in the place UXR-SHELL-007 gives it. Two things are counted there: the
[references](reference-overlays.md) of the open sketch, and the [parts in front of the selection](viewport.md#parts-in-front-of-the-selection) that are
drawn see-through. Free parts (E4) are not counted yet.

| File | What it does |
|---|---|
| `src/shell/status_block.h` | `StatusBlock`, a [workspace mode](adding-a-feature.md#a-new-workspace-mode): the pill, the panel over it, B, and View ▸ View status. It knows nothing of references |
| `src/shell/view_pill.h` | `ViewPill`: the round-ended button over the view, shared with the chip of the [section view](section-view.md) |
| `src/shell/reference_status.h` | `ReferenceStatus`: the count "2 REF" and the section References, one row per reference with its source ("Library part" for [the shape of a part](part-shapes.md#into-the-open-sketch), which follows nothing), an eye, "Copy into sketch" and "Remove" |
| `src/shell/see_through.h` | `SeeThrough`: the count "1 see-through", and the section See-through with "Parts in front are see-through: 1" and the names of the first twelve |
| `src/shell/sketch_overlays.h` | `setHidden()`, `copy()` and `remove()`, which the rows call; each is one undo step |
| `src/shell/settings.h` | `opensStatusBlock()`, kept in the member's profile |

## To add a count and a list

```cpp
block.add(owner, {[this] { return QList<StatusBlock::Count>{{n, tr("%1 free").arg(n), tr("%1 free parts").arg(n)}}; }, section});
```

- The function is asked again at every `StatusBlock::refresh()`; call that when the number changes. A count of zero is left out, and without any
  count there is no pill.
- The second text is what screen readers say.
- `section` is the widget in the list, or none. It is shown while its source counts something. With counts but no section the pill is shown and
  there is nothing to open.
- When `owner` is destroyed its count and its section go too.

`buildModes()` in `workspace_modes.cpp` makes the block and hands it to `ReferenceStatus` and `SeeThrough`.

## When it opens and closes

A click on the pill or B opens and closes the list, and only these two are kept as the member's choice. The list also closes 150 ms
(`StatusBlock::LEAVE`) after the pointer has left the pill and the list, when another tool starts, and when there is no list left; the choice stays.
A project opens with the block as the member last chose; if there is nothing to list yet, the block waits with it for the first list.

The panel takes its height from its rows, again each time their layout changes (`LayoutRequest` of the list), since rows have no height before they show.

When a row goes, the list becomes shorter and the pointer may stand beside it without having moved. That does not count as leaving: the block
closes with the next move of the pointer outside it.

## Its place

The pill is 12 px from the corner, the list 8 px above it, 440 px wide and at most 180 px high, and never up to the middle of the view; a longer list scrolls.
Where a table leaves the 3D view too low for the view cube, its buttons and the pill one above the other, the pill stands to the left of them.
Where even the table has no room and lies over the lower edge of the view, as the [cut list](cut-list.md) does at 200 % in a window of 1280 × 800, the pill stands
above the table.
The [preview of a step](history.md#pictures-of-the-steps-and-split-view) stands above `StatusBlock::top()` and moves with the signal `moved()`.
Where the 3D view draws into a window of its own, the pill is a native window too, cut to its round shape.

## Tests

| Test | What it checks |
|---|---|
| `viewport_status_block_test` | R-VIEW-005 TC-1 to TC-5 and UXR-SHELL-007 V1 at 1280 × 800: the counts, the list and its buttons, what closes it, the choice of two members, a source that goes, a lost source, the preview above the block, and the pill beside the view cube in a low view and above a table that lies over the view. Needs a graphics device |
| `viewport_see_through_test` | The count, the sentence and the names of see-through parts, and that they go with the selection |
| `screens_test`, `appearance_test` | SCR-SHELL-08 open, closed, with a hidden reference and with a lost source, at every scale and in every theme |

## Known limits

- With no sketch open no reference is listed, since none is drawn then.
- In a small window at 200 % there is room above the pill for about one row, and the rest of the list is reached by scrolling.
- The clause C4 of R-VIEW-005 is met for references and see-through parts; free parts are not counted yet, although there are joints now.
