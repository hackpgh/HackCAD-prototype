---
id: TC-2
title: Header
verifies: [C5, C6, C7]
---

GoogleTest.
Given the toaster with LED DIN on GPIO 8 and driver IN1 and IN2 on GPIO 4 and 5, when the header is exported, then it contains exactly the lines "#define LED_PIN 8", "#define MOTOR_IN1 4" and "#define MOTOR_IN2 5" and compiles in a C++ test file.
When MOTOR_IN2 is renamed MOTOR_IN1, then the export is refused and names GPIO 4 and GPIO 5; the name "2nd led" is stored as "PIN_2ND_LED".
