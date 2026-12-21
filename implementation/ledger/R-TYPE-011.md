---
requirement: R-TYPE-011
title: Show or hide toolbar pictures
status: partial
version: 0.12.0
date: 2026-12-21
issue: 307
---

# R-TYPE-011 — Show or hide toolbar pictures

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.12.0 | 2026-12-21 | partial | #307 | Audit of the implementation site: the clauses were reworded or added by later specification audits to match the code as built; the code was read again and is unchanged by this. What is recorded before still holds. | [Window and projects](../narrative/architecture/window.md), [Adding a feature](../narrative/architecture/adding-a-feature.md) |
| 0.2.0 | 2026-12-17 | partial | #38 | Picture toolbar: ToolButton draws a card (56 x 40 px picture, name, brief) while ToolBar::setPictures is on, which follows Settings::showsPictures (guided mode until chosen; the same setting as the timeline). Hide pictures / Show pictures at the right end of the bar; in a window lower than 640 px the bar shows names and hides the toggle. ToolCard shows after 500 ms on a compact button, under it, with the key and why the tool cannot be used. PictureOffer (SCR-SHELL-05.E6) counts Settings::toolUses, added when a tool starts, over the built tools on the bar, and offers once at 20 each. Test picture_toolbar_test (also at 200 %). Not met: the sketch toolbar shows no cards (C1) | [Window and projects](../narrative/architecture/window.md), [Adding a feature](../narrative/architecture/adding-a-feature.md) |
