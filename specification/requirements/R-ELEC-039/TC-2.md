---
id: TC-2
title: Trace a photo
verifies: [C1, C5, C6, C7, C8]
---

Qt Test.
Given a test photo stored sideways with an orientation mark, when it is opened, then it is upright.
When the ruler is marked, four corners, four holes and a port traced and the true length typed 5% larger than traced, then the tilt warning is shown and the board has the typed length.
When the project is saved, then its file does not contain the photo; with Keep the photo in the project ticked it does.
Given a photo that holds a place, a date, a camera and a colour profile, when it is kept, then none of them, and neither the name nor the path of the file, is in the saved project.
Given a file that is cut off, is no photo, claims 50000 × 50000 pixels or needs too much memory, then it is refused with a sentence and the window keeps working.
