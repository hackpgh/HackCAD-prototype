---
id: TC-3
title: Merging and refusing
verifies: [C6, C7]
---

GoogleTest.
Given net D9 with a given name and an unnamed net N1 with a lower ID, when their pins are connected, then one net named D9 with N1's ID holds all pins.
Given the night-light circuit, when a connection from U1 5V to U1 GND1 is requested, then the result is `net_name_conflict` with "5V" and "GND", and the serialised netlist is byte-identical to before.
When the same command says to keep "GND", then one net named GND holds 7 pins.
