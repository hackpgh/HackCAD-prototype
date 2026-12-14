---
id: TC-1
title: Copy and independence
verifies: [C1, C2, C4]
---

GoogleTest.
Given a linked two-layer board with 12 parts, 22 connections and 40 traces, when it is copied, then the copy has 12 parts, 22 connections and 40 traces, its part U3 can be moved, and one undo removes it.
When the KiCad file then moves U1, then the linked board's U1 has moved and the copy's has not.
Given a board linked as STEP with 3 components, then the copy has 3 parts and no nets.
