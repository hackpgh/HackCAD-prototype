---
id: TC-3
title: Smaller, too small, speed
verifies: [C5, C7, C8]
---

GoogleTest.
Given the night light on 100 × 70 mm, when Smaller board runs, then the outline is smaller, at least as many connections are routed, and nothing overlaps.
Given an outline that is just large enough, then nothing changes and "none found" is returned.
Given a board too small for its parts, then the parts that do not fit are named and the board is unchanged.
Given a generated board with 30 parts, then placement takes under 2 s (release build); cancelled, it returns within 100 ms.
