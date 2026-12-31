---
id: SCR-ASM-02
title: Explode and interference
status: active
version: pending
rev: 2
maturity: draft
area: ASM
kind: Panel
serves: [F-ASM-3]
satisfies: [F-ASM-3.AC1, F-ASM-3.AC2]
hash: 345515770aed
pins: [definition@0.12.4]
---

E1: Explode slider | joints | From "Assembled" to "Exploded", and a button that plays it; parts leave along their joint directions, last-joined first
E2: Build order | joints | Numbered list that follows the slider; a step is dragged to another place, or moved with Alt and an arrow key; a part that nothing lets out has a warning
E3: Include reference parts | - | "Include reference parts", on by default, so that travel envelopes and cameras count
E4: Overlaps | check result | Pairs with the size of the overlap; the largest first, 60 at most and "and 12 more"; click to zoom to it, with the overlap drawn red and hatched; left out while there are none
E5: Intended fits | fits on features, threads, library parts | Press fits, screws in their threads, inserts in their holes and screws of pocket-hole joints, listed apart, each with what it is, such as "Press fit"
E6: Tightest gap | check result | The two bodies with the least room between them that do not touch: "0.2 mm · Front shell to Back shell"
E7: Positions | joints | "Positions" with As shown, All open, or All closed; for the last two the parts are drawn where the check had them while a result is looked at
S1: state not checked: → the button says how many bodies it looks at, "Check 9 bodies"; while nothing is placed it checks the parts as they stand in Model, and says so
S2: state clean: → "9 bodies checked. 0 overlaps." with a check mark
S3: state overlaps: → E4 with a red triangle
S4: state out of date: a part, a joint or a fit changed → "Moved since this check" above the old result
S5: state checking: → "Checking… You can go on working." and the button is "Stop"
S6: state incomplete: a body could not be checked, or a joint did not reach its end → "Not checked:" with each name and why, or "Did not reach the end of its joint: Drawer"; the check mark is left out
I1: entry: Explode or Interference in the toolbar of Assembly, one panel for both; Interference puts the keyboard on the button of the check
I2: While Explode is open, Space switches between assembled and exploded, the left and right arrows go a step, and Esc closes it with the parts together and the view as it was
I3: While the panel is open parts can be chosen, but not moved
A1: Overlaps are read as "Wing overlaps Body left by 3.2 cubic millimetres"
