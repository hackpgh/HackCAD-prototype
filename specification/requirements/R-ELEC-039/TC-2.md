---
id: TC-2
title: Trace a photo
verifies: [C1, C5, C6]
---

Qt Test.
Given a test photo stored sideways with an orientation mark, when it is opened, then it is upright.
When the ruler is marked, four corners, four holes and a port traced and the true length typed 5% larger than traced, then the tilt warning is shown and the board has the typed length.
When the project is saved, then its file does not contain the photo; with Keep the photo ticked it does.
