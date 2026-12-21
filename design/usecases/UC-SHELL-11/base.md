---
id: UC-SHELL-11
title: Measure something in the model
status: active
version: 0.2.0
rev: 0
area: SHELL
maturity: draft
serves: [F-VIEW-7]
realizes: [F-VIEW-7.UC-1, F-VIEW-7.UC-2]
satisfies: [F-VIEW-7.AC1, F-VIEW-7.AC3, F-VIEW-7.AC4]
persona: [all]
screens: [SCR-SHELL-02, SCR-SHELL-10]
source: [SRC-18#p28, SRC-32]
hash: 035eeebcd64e
pins: [definition@0.8.1, design@0.13.4]
---

G1: Read a size from the model without changing it.
P1: A project with a visible body or sketch is open.
T1: The member wants to know a size, an angle or a gap.
S1: The member starts Measure from the toolbar, View ▸ Measure, command search or Shift+M; SCR-SHELL-10 opens.
S2: The member clicks a point, edge or face; its own size appears at once.
S3: The member clicks a second thing; the distance or angle between the two appears in the viewport and the panel.
S4: The member copies the value, or clicks something else to start the next measurement.
S5: The member presses Esc to finish.
X1: S2 — the wanted face is hidden → the member orbits or turns on a section or X-ray; the measurement stays on.
X2: S3 — the two picks touch or overlap → the panel says "Touching" or "Overlapping", with distance 0.
O1: The member has read the value; the project is unchanged.
<!-- file: prose.md -->
Measuring is a way of looking, like a section. The tool stays on between measurements, because members usually check several sizes in a row.
