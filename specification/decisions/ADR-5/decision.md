---
id: ADR-5
title: MIT licence, LGPL linked dynamically, no GPL
status: active
version: 0.2.0
rev: 0
page: ARCH.3
slot: decisions
order: 5
hash: df315b239a3c
---

D1: HackCAD's code is MIT; LGPL libraries are linked dynamically on the desktop; GPL code is never linked
O1: rejected: MPL-2.0 for our own code — kept only as a fallback
O2: rejected: GPL libraries where convenient — conflict with App Store terms and with reuse by others
O3: rejected: static linking of LGPL libraries on the desktop — users could not replace the library
C1: No library is added without a recorded evaluation and a pinned version
C2: Every package contains the licence of every library in it and says where its source is
