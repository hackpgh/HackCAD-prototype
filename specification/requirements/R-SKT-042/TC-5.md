---
id: TC-5
title: The panel's limits
verifies: [C7, C8, C9]
---

Framework: Qt Test.

**Given** the Text panel, and a test font without the letter ß.

**When** the words are empty; then "Maß" is typed in the test font; then the font list is opened.

**Then** OK is disabled at first; then the panel reads "ß isn't in this font; shown in the built-in font"; the built-in font is the first in the list.

Automated: shell test `viewport_sketch_text_test`, `theFieldIsEmpty` and `aCharacterTheFontLacks`; `viewport_artwork_test`, `theFontsAndTheirLetters`.
