---
id: TC-3
title: Several layouts and the rails
verifies: [C6, C7, C9, C10]
---

GoogleTest.
Given the night-light circuit placed on a half breadboard, when a 24 × 18 perfboard is added, then it lists all parts as parts to place and has no wires, the breadboard is unchanged, and the netlist still has 10 connections.
Given the same circuit before any layout, when a half breadboard is added, then its top rails carry 5V and GND and its bottom rails carry no net.
When the bottom + rail is given a net, then it carries it, and with none it carries none; the rails and places are the same after the project is saved and read again; a mini breadboard refuses, because it has no rails.
When a proto board is deleted, then the netlist is unchanged, and one undo brings the board back.
