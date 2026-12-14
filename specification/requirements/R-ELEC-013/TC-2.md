---
id: TC-2
title: Suggest KiCad once
verifies: [C4]
---

Qt Test.
Given a board with 50 connections, then no suggestion is shown.
When a 51st is added, then the panel suggests KiCad; after Not now and 5 more connections it is not shown again, and it is not shown after reopening the project.
