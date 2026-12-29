---
requirement: R-WOOD-012
title: Build order in an exploded view
status: implemented
version: 0.21.3
date: 2026-12-28
issue: 368
---

# R-WOOD-012 — Build order in an exploded view

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.3 | 2026-12-28 | implemented | #368 | The pictures of the history no longer put the pulled-apart parts back together when they come late, as they do on a busy computer: the finished part takes only its own stand-in out of the view (FinalResult::showStep) | [Test fit and build order](../narrative/architecture/test-fit.md), [The history of a part](../narrative/architecture/history.md) |
| 0.21.3 | 2026-12-28 | implemented | #82 | Print order opens the plan set with the exploded sheet, which numbers the parts in this order | [Test fit and build order](../narrative/architecture/test-fit.md), [Printed plans](../narrative/architecture/plans.md) |
| 0.21.3 | 2026-12-27 | implemented | #78 | Audit #371: clauses reworded to the code; as built. Built: the order follows the joints and can be dragged; slider, Play at one part a second and arrow keys pull copies apart in the view and put them together; a part that cannot go in is told with what is in its way; the model does not move; Print order waits for the plans | [Test fit and build order](../narrative/architecture/test-fit.md) |
| 0.2.0 | 2026-12-27 | implemented | #78 | Built: the order follows the joints and can be dragged; slider, Play at one part a second and arrow keys pull copies apart in the view and put them together; a part that cannot go in is told with what is in its way; the model does not move; Print order waits for the plans | [Test fit and build order](../narrative/architecture/test-fit.md) |
