---
id: DLG-EXPORT-05
title: Move a reference
status: active
version: 0.16.5
rev: 0
maturity: draft
area: EXPORT
serves: [F-XCH-3]
satisfies: [F-XCH-3.AC4]
over: SCR-SHELL-02
source: [SRC-15#p18]
hash: d4bc134ef718
pins: [definition@0.11.1, design@0.16.6]
---

E1: Position group | the reference's place | three fields with the letters X, Y and Z at their left: where the zero point of the file is in the project, in the project's units; the caption above says so
E2: "Move" button | fixed label | the default button, at the right, with a Cancel button left of it
S1: state refused: a field holds something that is not a length → the reason stands in amber under the fields, the focus goes back to that field, and nothing moves
S2: state unchanged: the fields equal the place now → Move only closes, without a step
I1: entry: "Move…" in the right-click menu of a reference in the model tree, or a double-click on its Import step in the history strip
I2: Move changes the place as one undo step and keeps the way the reference is turned; sketches and parts made on it are rebuilt; Esc or Cancel changes nothing
A1: focus starts in X with its text selected; the fields are announced with their letter, and the reason of S1 is announced
