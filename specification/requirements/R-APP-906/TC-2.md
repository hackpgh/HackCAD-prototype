---
id: TC-2
title: Slider and toaster step 1 turn on tool sets
verifies: [C1, C2, C6, C7]
---

**Given** the app at its start screen (`acceptance.S2.01` and `acceptance.S8.01`).
**When** the scripts click 3D print, turn on Motion and Electronics, type `cam-slider` or `flying-toaster`, and click Create.
**Then** the core reports type `print3d`, the tool sets `motion` and `electronics`, units `mm` and the typed name, and the tool-set switcher shows Model, Motion and Electronics.
