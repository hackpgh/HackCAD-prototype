---
requirement: R-TYPE-012
title: One picture per tool
status: partial
version: 0.11.1
date: 2026-12-21
issue: 307
---

# R-TYPE-012 — One picture per tool

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.11.1 | 2026-12-21 | partial | #307 | Audit of the implementation site: the clauses were reworded or added by later specification audits to match the code as built; the code was read again and is unchanged by this. What is recorded before still holds. | [Window and projects](../narrative/architecture/window.md), [Adding a feature](../narrative/architecture/adding-a-feature.md) |
| 0.2.0 | 2026-12-17 | partial | #38 | ToolWords holds each tool's brief of three to five words beside its picture name; toolbar cards, the hover card, menus (pictureIcon) and the command search draw the same picture from pictures.cpp. wordProblems() lists a tool without a picture or brief, and picture_toolbar_test fails on it outside its waiting list of 32 tools still to draw, which show the first letter of their name. Sharp at 100 % and 200 % with 3:1 outlines in light, dark and high contrast. Not met: pictures are drawn in code, not rendered from sample models (C2) or kept as SVG files (C3); a test, not the build, fails (C4); TC-2 not built | [Window and projects](../narrative/architecture/window.md), [Adding a feature](../narrative/architecture/adding-a-feature.md) |
