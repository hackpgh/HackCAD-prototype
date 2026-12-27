---
title: "Features: Fabrication process"
def_version: 0.12.3
status: draft
updated: 2026-12-27
page_id: FEAT.FAB
---

# Features: Fabrication process

### F-FAB-1 — Fabrication process per part

**Requires:** F-LIB-2, F-FEAT-1

**Problem.** A mill stand is plywood, acrylic, printed boxes and bought drawer slides. The laser operator does not want the plywood parts, and nobody wants to cut out the mill that the stand is for.

**Change.** Every body carries a small label saying how it is made: print, cut, laser, CNC, cast, bought or ref. The label decides which tools apply, which export a body goes to, and where it is listed. Bodies marked ref, such as the mill, are only there to design around: they are checked for clearance and never made or listed. One export sorts everything into a folder per process.

**F-FAB-1.UC-1 — Say how each part is made**

**Actor:** a member with a mixed project. **Precondition:** bodies exist.

**Goal:** each part goes to the right shop.

**Outcome:** every body has a process, which can be seen, changed and used as a filter.

**F-FAB-1.UC-2 — Hand each shop its own files**

**Actor:** a member ready to make things. **Precondition:** every body has a process.

**Goal:** one set of files per machine or shop, without sorting by hand.

**Outcome:** a folder per process holding only that process's parts, and no reference bodies.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.12.3 | 2026-12-27 | definition audit (#371): process of new, inserted and copied bodies, and bought bodies out of exports, as built |
| 0.12.2 | 2026-12-27 | as built (#74): the process of every body with its chip, menu and filter, which bodies count in which output, and the export by process |
| 0.2.0 | 2026-12-14 | Page created |
| 0.12.2 | 2026-12-27 | as built (#74): the process of every body with its chip, menu and filter, which bodies count in which output, and the export by process |
| 0.2.0 | 2026-12-14 | Page created |
