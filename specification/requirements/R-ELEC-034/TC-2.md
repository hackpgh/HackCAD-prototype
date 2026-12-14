---
id: TC-2
title: Templates and missing values
verifies: [C3, C5]
---

GoogleTest.
Given the template line "X={x_steps_per_mm} {{note}}", then the output is "X=80 {note}".
Given a template with {pan_speed} in line 12, then it is refused with line 12 and that name.
Given a slider whose pan has no motor, then the export is refused with "pan" and "motor".
