---
id: UC-LIB-03
title: Publish and use a sample project
status: active
version: 0.1.0
rev: 0
area: LIB
maturity: draft
persona: all
serves: [F-LIB-3]
realizes: [F-LIB-3.UC-2]
satisfies: [F-LIB-3.AC4]
screens: [DLG-LIB-02, SCR-LIB-03]
source: [SRC-15#p18, SRC-24#p25]
hash: 07f3037cfdf3
pins: [definition@0.3.0, design@0.4.8]
---

G1: Give others a whole project to start from, or start from one.
P1: The project is saved.
T1: The member clicks Library ▸ Publish as sample project, or opens the start screen.
S1: The member picks the gallery and ticks what goes along, such as the motion study and the pin map (DLG-LIB-02).
S2: The member clicks Publish; the card appears in the gallery.
S3: Another member clicks the card on the start screen (SCR-LIB-03) and then "Start from this".
S4: A new project opens with a name based on the sample.
X1: S2 — the network drive cannot be reached → Publish is refused and nothing is written.
X2: S3 — the sample was made with a newer HackCAD → "Made with a newer version", and opening it follows the normal rules for newer files.
O1: The sample is never changed by those who use it.
<!-- file: prose.md -->
A template is one part with open settings; a sample is a whole project to take apart and learn from.
