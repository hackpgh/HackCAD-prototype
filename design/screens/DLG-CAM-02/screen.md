---
id: DLG-CAM-02
title: Add setup
status: active
version: pending
rev: 2
maturity: draft
area: CAM
kind: Panel
serves: [F-CAM-1]
satisfies: [F-CAM-1.AC4, F-CAM-1.AC5]
hash: c5ee36acb2b1
pins: [definition@0.12.4]
---

E1: Flip | - | On X axis, On Y axis, or Same side up, each with the edge that goes over on hover
E2: Flip animation | stock and axis | The blank turns over in the viewport in 1.5 s, with its front edge marked and named and for a turn on the Y axis its left edge as well; the two pins stand still, and the part is drawn faintly as the model has it and does not turn; Replay in the panel repeats it
E3: Registration pins | job | Pin diameter (1/4 in), and two pins placed in the margin on the flip axis; for each its distance from the edge of the blank along the axis, which is typed
E4: Pin check | both setups | "Pin holes line up ✓", or "Pin 1 lands 1.0 in from its hole" with Put pins on the axis; below it a pin that stands in the part and how long the pins may be, so that the bit passes over them
E5: Flip wording | axis | "Turn the blank over so that the front edge goes to the back." or "Turn the blank over so that the left edge goes to the right.", also on the setup sheet
E6: Add setup button | - | Add setup, or Save when an existing setup is changed; creates the setup, adds the pin holes first in the first setup and the outline last in the last
S1: state no room: the margin is too small for the pins → "The margin must be at least 0.487 in for these pins." with Use this margin, which a blank with a margin has; for any other blank the line asks for a larger one
S2: state pins wrong: E4 reports an error → the setup can be added, but posting stays blocked
I1: entry: Add setup in the toolbar, or Change setup… in the right-click menu of a setup; Escape cancels
A1: With reduced motion on, the animation is replaced by three still pictures in the panel: before, half way and after; in the view the blank stays as it lies before the turn
