---
requirement: R-LIB-008
title: Approve parts for the space library
status: implemented
version: 0.21.0
date: 2026-12-25
issue: 341
---

# R-LIB-008 — Approve parts for the space library

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.21.0 | 2026-12-25 | implemented | #341 | Approval is off until the space turns it on: a folder without approval.settings takes parts, templates and samples onto the shelf at once, a stored choice stays; Ask for approval moved from the review dialog to Settings, page Files, read and written in the background; the badge on the Space chip is there only while something waits | [The space library and approval](../narrative/architecture/space-library.md) |
| 0.2.0 | 2026-12-25 | implemented | #341 | Approval is off until the space turns it on: a folder without approval.settings takes parts, templates and samples onto the shelf at once, a stored choice stays; Ask for approval moved from the review dialog to Settings, page Files, read and written in the background; the badge on the Space chip is there only while something waits | [The space library and approval](../narrative/architecture/space-library.md) |
| 0.2.0 | 2026-12-23 | implemented | #59 | A part is sent to the space from the Publish dialog (DLG-LIB-01) and waits for approval, or goes onto the shelf when approval is off | [The space library and approval](../narrative/architecture/space-library.md) |
| 0.2.0 | 2026-12-23 | partial | #58 | Requests wait for the admin (who may write to the approved folder); DLG-LIB-04 approves, returns with a reason, refuses a part that does not build; Ask for approval; earlier versions kept and brought back; sending from the rail waits for the Publish dialog (DLG-LIB-01) | [The space library and approval](../narrative/architecture/space-library.md) |
