---
id: TC-7
title: The first way at once, the others beside the window
verifies: [C4, C8]
---

GoogleTest `clash_wishes.first_way_at_once_the_others_beside` and `sketch_clash.ways_read_apart`; Qt Test `ViewportClashTest::theOtherWaysComeBeside`.

**Given** a clash with more than one way out: wishes of the test sketches, and the two halves in an open sketch with 50 typed for the width.

**When** the clash is asked for with its first way, and the other ways are read apart, on a copy of the model on another thread.

**Then** the first answer has one way and says more are looked for; the ways read apart are the same, in the same order, as all the ways asked for at once; a stop makes the search end with nothing. On the screen the card opens with one way and "Looking for other ways…", and later has the second way in its menu, with the focus where it was; the document is unchanged until a way is chosen, and choosing Keep new or pressing Esc while the search runs ends it, and nothing comes afterwards.
