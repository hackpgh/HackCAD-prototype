---
id: TC-3
title: Missing font and editing
verifies: [C4]
---

GoogleTest and Qt Test.

**Given** a project with text in a font that the second computer does not have.

**When** it is opened there; then the text is edited to TOASTER.

**Then** the solid is unchanged on opening; on editing, the member is told that the font is missing and which one is used instead.

Automated: core tests `artwork.words_in_a_font_that_is_not_here_stay_as_they_are` and `artwork.a_step_is_opened_again_without_its_font_or_file`; shell test `viewport_artwork_test`, `aFontThatIsNotHere`.
