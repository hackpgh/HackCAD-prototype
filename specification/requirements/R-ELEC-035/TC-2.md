---
id: TC-2
title: Unsafe circuits
verifies: [C3, C4, C5]
---

GoogleTest.
Given an E-stop between GPIO 4 and ground only, then there is an error that names the E-stop and the ESP32.
Given a relay coil driven by GPIO 5 and an E-stop on GPIO 4, then there is an error.
Given two motors of which one is supplied around the E-stop, then the error names that motor.
Given an E-stop without connections, then there is one warning and no error.
