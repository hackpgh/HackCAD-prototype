---
id: TC-2
title: Speed and no path
verifies: [C3, C5]
---

GoogleTest.
Given a generated board with 30 parts and 60 connections, when a part with 4 nets is moved, then the routing returns in under 200 ms (median of 20, release build); a newer move cancels the older one.
Given a move that leaves no clean path, then the result has an overlap and the part is at the new place.
