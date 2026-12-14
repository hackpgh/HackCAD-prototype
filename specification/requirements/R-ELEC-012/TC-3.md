---
id: TC-3
title: Speed and cancel
verifies: [C7]
---

GoogleTest.
Given a generated 220 × 88 mm two-layer board with 22 connections of which 21 are routed, when the last net is assisted, then it takes under 1 s (release build, median of 10); when cancel is requested during a run, then it returns within 100 ms with no change.
