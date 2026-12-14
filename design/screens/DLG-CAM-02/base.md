---
id: DLG-CAM-02
title: Add setup
status: active
version: 0.1.0
rev: 0
maturity: draft
area: CAM
kind: Panel
serves: [F-CAM-1]
satisfies: [F-CAM-1.AC4, F-CAM-1.AC5]
hash: 7d2bc68901f0
pins: [definition@0.2.0]
---

E1: Flip | - | On X axis, On Y axis, or Same side up
E2: Flip animation | stock and axis | The blank turns over in the viewport with front and back marked; Replay repeats it
E3: Registration pins | job | Pin diameter (1/4 in), and two pins placed in the margin on the flip axis; they drag only along the axis
E4: Pin check | both setups | "Pin holes line up" with a check mark, or "Pin 1 lands 1.0 in from its hole" with Put pins on the axis
E5: Flip wording | axis | "Turn the blank over so that the front edge goes to the back", also printed on the setup sheet
E6: Add setup button | - | Creates the setup, adds the pin holes first in the first setup and the outline last in the last
S1: state no room: the margin is too small for the pins → "The margin must be at least 12.4 mm for these pins" with Use this margin
S2: state pins wrong: E4 reports an error → the setup can be added, but posting stays blocked
I1: entry: Add setup in the toolbar; Escape cancels
A1: With reduced motion on, the animation is replaced by three still pictures: before, half way and after
<!-- file: prose.md -->
The flip is the step most often done wrong at the machine, so it is shown, checked and later printed.
