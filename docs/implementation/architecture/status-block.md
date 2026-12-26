---
title: The status block
---

# The status block

The pill in the lower-right corner of the 3D view and the list it opens, as the code on `main` is built (#63). It implements R-VIEW-005 on the
screen SCR-SHELL-08 (E1 to E3), in the place UXR-SHELL-007 gives it. So far one thing is counted there: the
[references](reference-overlays.md) of the open sketch. Free parts (E4) and see-through (E5) come with assemblies.

| File | What it does |
|---|---|
| `src/shell/status_block.h` | `StatusBlock`, a [workspace mode](adding-a-feature.md#a-new-workspace-mode): the pill, the panel over it, B, and View ▸ View status. It knows nothing of references |
| `src/shell/view_pill.h` | `ViewPill`: the round-ended button over the view, shared with the chip of the [section view](section-view.md) |
| `src/shell/reference_status.h` | `ReferenceStatus`: the count "2 REF" and the section References, one row per reference with its source ("Library part" for [the shape of a part](part-shapes.md#into-the-open-sketch), which follows nothing), an eye, "Copy into sketch" and "Remove" |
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

`buildModes()` in `workspace_modes.cpp` makes the block and hands it to `ReferenceStatus`.

## When it opens and closes

A click on the pill or B opens and closes the list, and only these two are kept as the member's choice. The list also closes 150 ms
(`StatusBlock::LEAVE`) after the pointer has left the pill and the list, when another tool starts, and when there is no list left; the choice stays.
A project opens with the block as the member last chose; if there is nothing to list yet, the block waits with it for the first list.

The panel takes its height from its rows, again each time their layout changes (`LayoutRequest` of the list), since rows have no height before they show.

When a row goes, the list becomes shorter and the pointer may stand beside it without having moved. That does not count as leaving: the block
closes with the next move of the pointer outside it.

## Its place

The pill is 12 px from the corner, the list 8 px above it, 440 px wide and at most 180 px high, and never up to the middle of the view; a longer list scrolls.
The [preview of a step](history.md#pictures-of-the-steps-and-split-view) stands above `StatusBlock::top()` and moves with the signal `moved()`.
Where the 3D view draws into a window of its own, the pill is a native window too, cut to its round shape.

## Tests

| Test | What it checks |
|---|---|
| `viewport_status_block_test` | R-VIEW-005 TC-1 to TC-5 and UXR-SHELL-007 V1 at 1280 × 800: the counts, the list and its buttons, what closes it, the choice of two members, a source that goes, a lost source, and the preview above the block. Needs a graphics device |
| `screens_test`, `appearance_test` | SCR-SHELL-08 open, closed, with a hidden reference and with a lost source, at every scale and in every theme |

## Known limits

- With no sketch open no reference is listed, since none is drawn then.
- In a small window at 200 % there is room above the pill for about one row, and the rest of the list is reached by scrolling.
- The clause C4 of R-VIEW-005 is met for references only.
