---
requirement: R-VIEW-006
title: Section view in the viewport
status: implemented
version: 0.21.1
date: 2026-12-25
issue: 69
---

# R-VIEW-006 — Section view in the viewport

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.1 | 2026-12-25 | implemented | #69 | Audit #354: C1, C5 and C7 as built: offset by arrow or typing, Flip, no project picture with a cut, the chip and Close section. Built: Section view (SectionMode, SectionPanel, ViewPill): a plane front, top, right or on a picked flat face, with offset, arrow and Flip, hides one side of the bodies in the 3D view and fills the cut faces with hatching (render/cut, Scene::slice, the shaders); searching and boxes find only what is left; the chip Section on after Done; nothing of the document, exports or project picture changes; cut_test, viewport_section_test TC-1 and TC-2, benchmark section_drag_500k for TC-3. The limit of 30 frames per second on the hardware floor is a manual check that is not done yet | [The section view](../narrative/architecture/section-view.md) |
| 0.2.0 | 2026-12-25 | implemented | #69 | Section view (SectionMode, SectionPanel, ViewPill): a plane front, top, right or on a picked flat face, with offset, arrow and Flip, hides one side of the bodies in the 3D view and fills the cut faces with hatching (render/cut, Scene::slice, the shaders); searching and boxes find only what is left; the chip Section on after Done; nothing of the document, exports or project picture changes; cut_test, viewport_section_test TC-1 and TC-2, benchmark section_drag_500k for TC-3. The limit of 30 frames per second on the hardware floor is a manual check that is not done yet | [The section view](../narrative/architecture/section-view.md) |
