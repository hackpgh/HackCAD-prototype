---
id: TC-6
title: The count shortens first, then the filter's words
verifies: [C9]
---

Framework: Qt Test (viewport_marks_zoom_test, theCountShortensFirst).

**Given** a busy sketch with more than one mark hidden, drawn in a window that is narrowed step by step, at 100 % and at 200 % interface scale.

**When** the window narrows until the hint bar has no room for its parts.

**Then** the count reads "N hidden" before the buttons of the mark filter say All, Dimensions and None; the buttons never become narrower than the words they show; a compact button's tooltip starts with its full words and its accessible name is its full words.
