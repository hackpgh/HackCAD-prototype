---
id: TC-2
title: No path, and vias
verifies: [C4, C5]
---

GoogleTest.
Given a one-layer board where a locked trace of net GND from edge to edge separates two pads of net SDA, when SDA is assisted, then the result names GND and the board is byte-identical to before.
Given the same board with two layers, then SDA is routed on the other layer without a via, as pads go through the board; with three such traces, on the top, the bottom and the top layer in turn, it is routed with two vias.
Given a two-layer board with a path on the same side that is 1.4 times the shortest, then no via is used.
