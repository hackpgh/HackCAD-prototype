---
id: UXR-HELP-001
title: What fades and what stays
status: active
version: 0.1.0
rev: 0
maturity: draft
area: HELP
serves: [F-TYPE-4]
satisfies: [F-TYPE-4.AC2, F-TYPE-4.AC3]
source: [SRC-16#p11]
applies_to: [SCR-HELP-01, SCR-HELP-02]
hash: bfea7e37a0f4
pins: [definition@0.11.2, design@0.16.15]
---

C1: A tool's hints MUST shorten after three successful uses and stop after six, counted per tool and per member.
C2: Help ▸ "Reset hints" MUST bring every hint back.
C3: Step cards of tools with five or more steps MUST stay, reduced to a progress line once learned.
C4: Error coach messages and Why lines MUST NOT fade.
C5: Turning guided mode off MUST hide hints and step cards only; no tool, value or check disappears.
V1: Using one tool six times removes its hint, leaves another tool's hint and leaves the error coach.
