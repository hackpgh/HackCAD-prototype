---
id: TC-2
title: Cap height, thin wall and stick
verifies: [C3, C5, C6]
---

GoogleTest.
Given a board top at Z 10, a switch 5 mm high, a cap 4 mm above the switch and a shell from Z 15.8 to Z 17.8, then the cap stands 1.2 mm above the case.
When the shell is moved up by 1.5 mm, then the cap is 0.3 mm below the case and a warning is given.
Given two openings with 0.5 mm of wall between them, then a warning gives 0.5 mm.
Given a stick that tilts 25° and an opening it touches at 20°, then the result is 20°.
