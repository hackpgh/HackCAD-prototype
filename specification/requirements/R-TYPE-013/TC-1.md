---
id: TC-1
title: Every multi-step tool has a card
verifies: [C1]
---

Qt Test over the tool register of the running window, so that a tool added later without an entry fails it. Tools that are done in one click, or only read, are listed there by name with the reason.

**Given** all registered tools.
**When** those that need more than one input are listed.
**Then** each has a step list with at least two steps, a text of at most 60 characters per step, and a condition that is false at the start.
