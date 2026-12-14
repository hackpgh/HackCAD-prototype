---
id: TC-3
title: Paste on screen
verifies: [C4]
---

Qt Test.
Given a project with the night light's parts and a clipboard with its 10 connections and one faulty line, when Paste pin list is clicked, then 10 lines are ticked and 1 has a reason; nothing is in the netlist yet.
When it is confirmed, then the netlist has 10 connections, and one undo removes them all.
