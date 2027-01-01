---
id: TC-2
title: Rails to nets
verifies: [C3]
---

GoogleTest.
Given rails in use that hold U1's 5V pin and U1's GND pin and have no net, when the breadboard is promoted, then the nets are named 5V and GND.
Given a rail that holds only resistor leads, then promoting without a name returns `rail_needs_name` with that rail, and with the name "VMOT" creates that net; the name of another net is refused.
