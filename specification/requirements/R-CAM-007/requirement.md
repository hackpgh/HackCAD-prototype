---
id: R-CAM-007
title: Feeds and speeds presets within the machine's limits
status: active
version: pending
rev: 3
page: REQ.CAM
slot: reqs
order: 7
source: [F-CAM-3.AC4, F-CAM-3.C4]
constrained_by: [A-CAM-1, A-PROF-1]
design: [SCR-CAM-02.E5]
requires: [R-CAM-005, R-CAM-004]
hash: 0493bc2f9856
pins: [specification@0.21.3]
refs: [A-CAM-1, A-UI-1]
---

C1: A-CAM-1 MUST work out the feed as spindle speed x flutes x chip load, with the chip load from the tool's entry for the material, multiplied by 0.7 for Gentle, 1.0 for Normal and 1.25 for Fast.
C2: A-CAM-1 MUST default to Normal.
C3: A-CAM-1 MUST limit the spindle speed to the machine's range first and then work out the feed from the limited speed.
C4: A-CAM-1 MUST limit the feed to the machine's maximum.
C5: A-CAM-1 MUST report that the value was limited.
C6: A-CAM-1 MUST set the plunge feed to 30% of the feed, and no higher than the machine's maximum Z feed.
C7: A-CAM-1 MUST NOT supply a feed when the tool has no chip load for the material.
C8: A-CAM-1 MUST ask for the missing chip load.
C9: A-CAM-1 MUST refuse an edited feed, plunge or spindle speed that is not a finite number greater than zero or that is above the machine's limit.
C10: A-CAM-1 MUST keep the last valid value.
C11: A-UI-1 MUST show the spindle speed, feed, plunge and chip load beside the preset, with their units.
C12: A-CAM-1 MUST work out the depth per pass from the tool's entry for the material, multiplied by 0.7 for Gentle and by 1.0 for Normal and Fast, so that no preset goes deeper than published, and the number of passes from it.
C13: A-CAM-1 MUST NOT supply a depth per pass when the tool has none for the material.
C14: A-UI-1 MUST say beside the numbers where they come from and that nobody has cut with them yet, with the advice to start with Gentle on a piece of scrap.
C15: A-UI-1 MUST say by how many percent the feed lies above the one that the chip load of the bit gives at the same spindle speed, with that feed, and call it published only when a source is named for the numbers; it says nothing when a limit of the machine holds the feed at or below it.
C16: A-CAM-1 MUST take a circuit board as a material of its own, for which no bit of the starter set brings a number, and MUST NOT go by the stock of the project for a circuit board or a bought part.
V1: The three presets give three feeds in the ratio 0.7 : 1 : 1.25 until a machine limit is reached.
