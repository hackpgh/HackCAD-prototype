---
id: TC-1
title: One count everywhere (S9 step 8)
verifies: [C1, C2, C5, C6, C7]
---

Qt Test.
Given the stored night light result with 5V open behind D2, when the board is shown, then the card reads "Routed 9 of 10 connections · 0 jumpers · board 70 × 50 mm" and "5V has to cross D2.", the tree reads "Connections 9 / 10" without segments, the status bar shows 1 open connection and the status block 0 free.
When the pointer is on the open row, then the 5V airwire and the D2 trace are highlighted; when the Connections row is expanded, then the segments are listed.
When S1 is locked, then the status block counts the other 5 parts as free.
