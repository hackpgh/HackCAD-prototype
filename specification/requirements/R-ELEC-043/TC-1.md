---
id: TC-1
title: Only the nets concerned
verifies: [C2, C4, C7]
---

GoogleTest.
Given the stored night light board with J1, when S1 is moved by 10 mm into free space, then nets D2 and GND have new traces, nets D9, LED_A and A0 are connected as before, and the design check gives 0 errors.
Given the D2 trace locked, when S1 is moved, then the D2 trace is identical, one airwire of D2 and one error for the loose trace end are reported.
When Tidy routing is run, then the locked trace is identical and all other nets are routed again.
