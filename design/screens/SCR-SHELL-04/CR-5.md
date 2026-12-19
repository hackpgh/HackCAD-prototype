---
id: SCR-SHELL-04.CR-5
target: SCR-SHELL-04
kind: correction
version: 0.13.1
date: 2026-12-18
issue: "#252"
summary: "as built (#252): E3 counts solid bodies only and is blank with only sketches selected"
pins: [definition@0.8.0]
from: 9286c248362f
to: 44eb8cd5aedd
---

## Clauses

@ E3 edit
~ Selection summary | the selection | such as "1 face · 1,600 mm²", "3 [-bodies";-]{+bodies", counting solid bodies only;+} blank with no selection{+ and with only sketches selected+}

## Files

(none)
