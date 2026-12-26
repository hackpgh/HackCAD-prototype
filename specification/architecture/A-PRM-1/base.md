---
id: A-PRM-1
title: Parameter engine
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 7
level: component
realizes: [F-PRM-1, F-PRM-2, F-PRM-3, F-PRM-4]
hash: 49816598ff6e
---

P1: provides: `parse(expression)` — a checked formula with its units, or the position and reason of the error
P2: provides: `evaluate(parameters, scopes, variant)` — every value in millimetres, degrees, count or yes/no
P3: provides: dependency order, uses of a name, and the loop when a cycle is found
P4: provides: autocomplete list with current values
U1: uses A-PROF-1 — read-only printer and machine values
K1: A cycle MUST be refused with the names in the loop, and the previous values MUST stay in force
K2: Values in the printer, material and template scopes MUST NOT be changed by a document command that edits parameters
K3: A formula that adds a length to an angle, or divides by zero, MUST be refused with a reason
K4: Evaluation MUST NOT run any code other than the built-in arithmetic and functions
<!-- file: prose.md -->
Evaluates named values and formulas. A formula can use other parameters and mix units, such as `travel + 100` or `3 in + 5 mm`; parameters are evaluated in dependency order and a cycle is refused with the loop named (SRC-15#p39, SRC-15#p46).

Names are looked up in scopes. A name used in a part is found in that part first, then in the project. `printer.slip`, `stock.thickness` and `gear.teeth` name the printer, material and template scopes, which are read-only here and come from a profile, the stock a part was cut from, or a library part (SRC-15#p39, SRC-18#p5). Variant tables are sets of parameter values, so a variant is only another way to fill in the same parameters.

The engine is a pure function from a parameter table to values, with no knowledge of features. The document store asks it to check an expression before a command is accepted; the evaluator asks it for values.
