---
id: TC-4
title: Undo and deletion
verifies: [C8, C9]
---

GoogleTest.
Given the night-light circuit, when LDR1 is deleted, then net 5V still exists with 1 pin and 0 connections, and the total is 8.
When U1 is also deleted, then net 5V exists with no pins.
When undo is called twice, then the netlist equals the original.
