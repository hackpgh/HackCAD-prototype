---
id: TC-1
title: The slider's values (S2 step 23)
verifies: [C1, C2, C4, C6]
---

GoogleTest.
Given the slider with a 200-step motor at 1/16, a 20-tooth GT2 pulley, 3 : 1 gears on the pan, limits 0 to 500 mm and −45° to 45°, and pins from the 2-axis preset, when it is exported for FluidNC, then the YAML parses, the slide has 80 steps per mm and 500 mm of travel, the pan has 26.667 steps per degree and 90° of travel, and the pins equal the netlist's.
When it is exported for Marlin, then the steps line reads 80, 26.667 in axis order.
When the system language uses a decimal comma, then the files are byte-identical apart from the date.
