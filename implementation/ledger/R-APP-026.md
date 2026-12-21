---
requirement: R-APP-026
title: Scale, themes, contrast and motion
status: partial
version: 0.12.5
date: 2026-12-21
issue: 307
---

# R-APP-026 — Scale, themes, contrast and motion

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.12.5 | 2026-12-21 | partial | #307 | Audit of the implementation site: the clauses were reworded or added by later specification audits to match the code as built; the code was read again and is unchanged by this. What is recorded before still holds. | [Window and projects](../narrative/architecture/window.md) |
| 0.10.28 | 2026-12-18 | partial | #219 | With letters twice as wide, at every scale from 100 to 200 %, the conflict card, the parameters panel and the start screen keep all their text (C2): the card's Remove another rule instead and the two lines of the tutorial card go on in a second line, and the tabs of the parameters panel keep their whole names, the search and + Add going below them, instead of scroll arrows on top of each other. Normal letters look as before, but that button is 1 px higher, as high as its neighbours. Test shell.three_screens_with_wider_letters. Not met with such letters: C2 for the sketch's hint bar and, at 175 %, the left label of the split panel. Not met, as before: C7 for the start screen's name field and units, the status bar's units, the axis widget's balls and rows of lists; C4 for disabled words. Not there yet: C5, C6, other languages | [Window and projects](../narrative/architecture/window.md) |
| 0.10.24 | 2026-12-17 | partial | #189 | The top row of the main window fits 1280 x 800 at 200 % with letters twice as wide (C2): when tabs, type chip and search field do not fit side by side, the search field becomes a magnifier icon that opens the search, and beyond that the tab names are shortened with a tooltip. Measured in a 3D print project: 1312 px before, 1280 now. TC-5. Not met, as before: C7 for the start screen's name field and units, the status bar's units, the axis widget's balls and rows of lists; C4 for disabled words. Not there yet: C5, C6, other languages | [Window and projects](../narrative/architecture/window.md) |
| 0.2.0 | 2026-12-15 | partial | #157 | A dialog looks the same at a scale whichever way the scale was reached, and no text is cut: the rule for the scroll bar and for moving a setting below its name no longer depends on the sizes before. Where the Theme choices do not fit beside the word, they stand below it. Also the kinds of object dialog and the start screen. Not met, as before: C7 for the start screen's name field and units, the status bar's units, the axis widget's balls and rows of lists (below 24 px at 100 %); C2 for names of groups with Show all tools, which get shorter with a tooltip; C4 for disabled words that Qt draws in light and dark. Not there yet: preview and error states (C5), playback (C6), other languages | [Window and projects](../narrative/architecture/window.md) |
| 0.2.0 | 2026-12-15 | partial | #157 | Settings > Appearance: theme (System, Light, Dark, High contrast) and interface scale from 100 % to 200 %, at once and without a restart, per member. Every built screen checked at each scale in 1280 x 800. Not met: C7 for the start screen's name field and units, the status bar's units, the axis widget's balls and rows of lists (below 24 px at 100 %); C2 for names of groups with Show all tools, which get shorter with a tooltip; C4 for disabled words that Qt draws in light and dark. Not there yet: preview and error states (C5), playback (C6), other languages | [Window and projects](../narrative/architecture/window.md), [Screens and mockups](../narrative/architecture/screens.md) |
