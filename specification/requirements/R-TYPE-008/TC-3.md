---
id: TC-3
title: Nothing typed, nothing found
verifies: [C7]
---

Qt Test, shell.

**Given** a member who used Sketch, Extrude, Fillet, Shell, Hole and Pattern in this order.
**When** search is opened, and then "qqq" is typed.
**Then** it lists Pattern, Hole, Shell, Fillet and Extrude; then "Nothing matches “qqq”" with "Browse all tools".
