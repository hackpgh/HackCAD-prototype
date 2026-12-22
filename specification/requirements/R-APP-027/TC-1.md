---
id: TC-1
title: The marked language
verifies: [C1, C4]
---

Qt Test, shell: `screen_words_test`. As built, the marks come from a translator that the test installs, which wraps every text it is asked for, instead of a generated file; "every screen" is every screen and state registered for the screen pictures, with their menus and dialogs where those are registered.

**Given** a generated catalogue in which every text is wrapped, such as "[!! Save !!]", placed in the translations folder.
**When** the app starts with it and every screen, menu and dialog is opened.
**Then** every visible text is marked, except names the member typed, numbers and units, and file names.
