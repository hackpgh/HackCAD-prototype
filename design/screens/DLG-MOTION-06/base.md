---
id: DLG-MOTION-06
title: Lift mechanism
status: active
version: 0.1.0
rev: 0
maturity: draft
area: MOTION
kind: Panel
serves: [F-MOT-4]
satisfies: [F-MOT-4.AC1, F-MOT-4.AC2, F-MOT-4.AC3, F-MOT-4.AC4]
hash: 95839349d7ae
pins: [definition@0.2.0]
---

E1: Weight bar | moving part and spring range | The range drawn as a band with the weight as a marker, and the numbers "10.2 lb · range 14 to 22 lb"
E2: What it means | result | "The panel is lighter than the spring range, so it would rise a little on its own."
E3: Suggestion | library | "Use the light-duty mechanism (its range includes 10.2 lb)" as a button
E4: Mounting rules | library part | The maker's rules, such as "Set back 1 1/2 in from the front edge"
S1: state good: the weight is in range → green band, check mark and "Good match"
S2: state poor: outside the range, but not dangerous → amber with an exclamation circle
S3: state bad: too heavy, or far too light → red with a warning triangle
S4: state unknown: no material → "Weight unknown. Set a material for Lift panel."
I1: entry: opens when a part with a spring range is inserted, and from its right-click menu
A1: The result word is always shown beside the bar, and is read out when it changes
<!-- file: prose.md -->
Compares the part on the screen with the hardware to be bought.
