---
id: A-PRM-1
title: Parameter engine
status: active
version: pending
rev: 2
page: ARCH.1
slot: elements
order: 7
level: component
realizes: [F-PRM-1, F-PRM-2, F-PRM-3, F-PRM-4]
hash: a9f44de038ae
refs: [A-PROF-1]
---

P1: provides: `parse(expression)` — a checked formula with its units, or the position and reason of the error
P2: provides: `evaluate(parameters, scopes, variant)` — every value in millimetres, degrees, count or yes/no
P3: provides: dependency order, uses of a name, and the loop when a cycle is found
P4: provides: autocomplete list with current values
P5: provides: the table of variants, and sets of parameters written and read as text
P6: provides: the smallest and largest size that a tolerance allows, and the built-in table of ISO 286 fits with its source
U1: uses A-PROF-1 — read-only printer and machine values
K1: A cycle MUST be refused with the names in the loop, and the previous values MUST stay in force
K2: Values in the printer, material and template scopes MUST NOT be changed by a document command that edits parameters
K3: A formula that adds a length to an angle, or divides by zero, MUST be refused with a reason
K4: Evaluation MUST NOT run any code other than the built-in arithmetic and functions
