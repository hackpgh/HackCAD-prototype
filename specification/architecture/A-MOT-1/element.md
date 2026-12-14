---
id: A-MOT-1
title: Motion links and studies
status: active
version: 0.2.0
rev: 0
page: ARCH.1
slot: elements
order: 16
level: component
realizes: [F-MOT-1, F-MOT-2, F-MOT-3, F-MOT-4]
hash: 621707e31741
---

P1: provides: links and drives — gear, belt, lead screw and rack ratios between joints, and a motor on a joint
P2: provides: `study(mechanism, range, steps)` — joint values per step, collisions and clearances, as a cancellable job
P3: provides: generators — gear pair, belt and pulley, rack, cam, bevel and worm, with their joints and link
P4: provides: linkage check — type, swing angle and suggested lengths, and bars made from the sketch
P5: provides: drive figures — belt length, steps per mm, steps per degree, and the spring or lift hardware match
U1: uses A-ASM-1 — joints, transforms and interference at each step
U2: uses A-EVAL-1 — registers gear, pulley and cam feature types
U3: uses A-DOC-1 — commands for links, drives and studies
U4: uses A-LIB-1 — motors, pulleys, belts and lift hardware
K1: A link MUST keep its ratio exactly: after any number of turns the driven joint is where the ratio says, within 1e-6 of a turn
K2: A study MUST NOT change the document
K3: A drive MUST stop at a joint's limits and report which limit was reached
