---
id: SCR-LIB-03
title: Sample gallery on the start screen
status: active
version: pending
rev: 4
area: LIB
maturity: draft
serves: [F-LIB-3]
satisfies: [F-LIB-3.AC4]
source: [SRC-15#p18, SRC-15#p29, SRC-15#p38, SRC-24#p25]
hash: 9eea34d12ef2
pins: [definition@0.11.2]
---

E1: Sample cards | samples of HackCAD, of the space and the member's own | picture (moving for a project with a motion study), title, owner, project type; for the space's admin, samples that wait for approval show "Waiting for approval".
E2: Type filter | All, Woodworking, 3D print, Electronics, Machining | All by default; a row of buttons under the "Samples" heading.
E3: Sample details | after a click on a card, under the cards | picture, title, description, owner, what is included, and "Start from this"; for the space's admin on a sample that waits, a reason, "Return" and "Approve".
S1: no samples: "No samples yet · Publish a project from Project ▸ Publish as sample project".
S2: space library offline: the built-in samples and the member's own, with "Space samples are offline".
I1: "Start from this" creates a new, unsaved project; the sample stays as it is.
I2: with reduced motion switched on in the operating system, moving pictures stand still.
A1: cards are announced with title, type and owner.
