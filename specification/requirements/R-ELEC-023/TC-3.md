---
id: TC-3
title: Clearance and port (S8 step 19)
verifies: [C6, C7]
---

Qt Test.
Given a body with a 3 mm gap around an ESP32-C3 SuperMini on its floor and a hole in front of the USB port, when Design check is clicked, then it reads "3 mm clear around every part" and "USB port lines up with the side hole".
When the module is moved 2 mm along the wall, then the port row is a warning.
