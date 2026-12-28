---
id: SCR-WOOD-04
title: Test fit and build order
status: active
version: pending
rev: 4
maturity: draft
area: WOOD
serves: [F-WOOD-8]
satisfies: [F-WOOD-8.AC1, F-WOOD-8.AC2, F-WOOD-8.AC3, F-WOOD-8.AC4]
source: [SRC-15#p11, SRC-16#p20]
hash: 350fbe8a3d65
pins: [definition@0.12.3]
refs: [DLG-WOOD-03]
---

E1: Result line | last check | "✓ All joints fit" in green, or "⚠ 2 places to look at"; "Testing the fit …" while it runs
E2: Places list | gaps and overlaps, largest first | "Gap 1/16 in · Shelf 2 in Left side", with "Fix fit" and "Show", in a frame that is amber for a gap and red and hatched for an overlap
E3: Build order | steps | numbered list of parts; drag to reorder, or Alt with the up and down arrows; a part that cannot go in at its step has a warning that names the parts in the way
E4: Explode slider | — | from together to apart; "▶ Play" steps through the order, one second a part, and turns into "❚❚ Pause"
E5: Print order | — | opens the plans (DLG-WOOD-03) with the exploded sheet ticked, where the parts have the numbers of this order; grey with "Join two parts first" without joints
S1: state nothing to check: no joints → "Join two parts to test the fit", without places and without a build order
S2: state found: → each place is outlined in amber (gap) or red and hatched (overlap) in the view
S3: state playing: the part of the current step moves in along its joint; the list marks the step
I1: entry: "Test fit" in the toolbar; it also runs by itself after each change of a project that has joints
I2: click a place or its "Show" → the parts come together and the view zooms to it; closing the tool brings back the view as it was
I3: Space → plays or pauses; left and right arrows step, also while the slider has the keyboard
A1: with reduced motion the steps change without animation
