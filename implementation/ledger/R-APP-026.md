---
requirement: R-APP-026
title: Scale, themes, contrast and motion
status: partial
version: 0.2.0
date: 2026-12-15
issue: 157
---

# R-APP-026 — Scale, themes, contrast and motion

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.2.0 | 2026-12-15 | partial | #157 | A dialog looks the same at a scale whichever way the scale was reached, and no text is cut: the rule for the scroll bar and for moving a setting below its name no longer depends on the sizes before. Where the Theme choices do not fit beside the word, they stand below it. Also the kinds of object dialog and the start screen. Not met, as before: C7 for the start screen's name field and units, the status bar's units, the axis widget's balls and rows of lists (below 24 px at 100 %); C2 for names of groups with Show all tools, which get shorter with a tooltip; C4 for disabled words that Qt draws in light and dark. Not there yet: preview and error states (C5), playback (C6), other languages | [Window and projects](../narrative/architecture/window.md) |
| 0.2.0 | 2026-12-15 | partial | #157 | Settings > Appearance: theme (System, Light, Dark, High contrast) and interface scale from 100 % to 200 %, at once and without a restart, per member. Every built screen checked at each scale in 1280 x 800. Not met: C7 for the start screen's name field and units, the status bar's units, the axis widget's balls and rows of lists (below 24 px at 100 %); C2 for names of groups with Show all tools, which get shorter with a tooltip; C4 for disabled words that Qt draws in light and dark. Not there yet: preview and error states (C5), playback (C6), other languages | [Window and projects](../narrative/architecture/window.md), [Screens and mockups](../narrative/architecture/screens.md) |
