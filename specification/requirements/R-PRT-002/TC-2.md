---
id: TC-2
title: Expressions follow the printer
verifies: [C3, C4]
---

GoogleTest.

**Given** a project with the MK4 and a parameter `bore = 22 - printer.press`, and a second profile with press = 0.12,
**when** `bore` is read, then the second printer is chosen,
**then** `bore` is 21.95, then 21.88; setting `printer.press = 0.3` from the project is refused as read-only.
