---
id: SCR-MACH-04.CR-3
target: SCR-MACH-04
kind: correction
version: pending
date: 2026-12-28
issue: "#87"
summary: "as built (#87): the empty list of marked faces says what to do first in the form that all empty panels have"
pins: [definition@0.12.3]
from: b038a5624902
to: 896caea69a4a
---

## Clauses

@ E2 edit
~ Faces list | marked faces | name and finish, with "Remove mark" below for the chosen one; hover highlights; empty it says "No face is marked [-yet.-]{+yet ·+} Click the faces in the model that a machine will cut to [-size.";-]{+size";+} a mark whose face is gone or changed stays in the list and says so

## Files

(none)
