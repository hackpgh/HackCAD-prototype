---
id: UC-SHELL-05
title: Keep the working part visible in an assembly
status: active
version: 0.17.4
rev: 2
maturity: draft
area: SHELL
serves: [F-VIEW-4, F-VIEW-5]
realizes: [F-VIEW-4.UC-1, F-VIEW-5.UC-1]
satisfies: [F-VIEW-4.AC1, F-VIEW-4.AC2, F-VIEW-5.AC1, F-VIEW-5.AC2]
persona: [all]
screens: [SCR-SHELL-02, SCR-SHELL-08]
flow: FL-SHELL-05
source: [SRC-26#p14, SRC-16#p6, SRC-16#p30]
hash: ff156d96705b
pins: [definition@0.12.4, design@0.17.4]
refs: [SCR-SHELL-02, SCR-SHELL-08]
---

G1: See a part behind others, and know why the view looks the way it does.
P1: An assembly or a sketch with references is open.
T1: The member selects a part that other parts hide.
S1: In SCR-SHELL-02 the member selects the lift panel; the parts in front of it fade and keep dashed edges.
S2: The member drags the panel, and its mechanism stays visible.
S3: The member clicks the pill in SCR-SHELL-08; it lists references, free parts and "Parts in front are see-through: 1" with the names of these parts.
S4: With a sketch open that shows a reference, the member hides it with its eye button.
S5: The member clicks empty space; the selection clears and every part is solid again.
X1: S3 — there is nothing to report → there is no pill
O1: The part was visible throughout; no part was hidden by hand.
