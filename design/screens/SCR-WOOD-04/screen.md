---
id: SCR-WOOD-04
title: Test fit and build order
status: active
version: 0.4.0
rev: 1
maturity: draft
area: WOOD
serves: [F-WOOD-8]
satisfies: [F-WOOD-8.AC1, F-WOOD-8.AC2, F-WOOD-8.AC3, F-WOOD-8.AC4]
source: [SRC-15#p11, SRC-16#p20]
hash: b677461b603b
pins: [definition@0.3.0]
---

E1: Result line | last check | "All joints fit" with a green check mark, or "2 places to look at"
E2: Places list | gaps and overlaps | "Gap 1/16 in · Shelf 2 in Left side", with "Fix fit" and "Show"
E3: Build order | steps | numbered list of parts; drag to reorder
E4: Explode slider | — | from together to apart; "Play" steps through the order
E5: Print order | — | adds the exploded sheet to the plans
S1: state nothing to check: no joints → "Join two parts to test the fit"
S2: state found: → each place is outlined in amber (gap) or red and hatched (overlap) in the view
S3: state playing: the part of the current step moves in along its joint; the list marks the step
I1: entry: "Test fit" in the toolbar; it also runs after every joint
I2: click a place → the view zooms to it
I3: Space → plays or pauses; left and right arrows step
A1: with reduced motion the steps change without animation
