---
id: R-APP-907
title: Window pictures are compared with accepted baselines
status: active
version: 0.6.1
rev: 2
page: REQ.APP
slot: reqs
order: 907
source: [ADR-7.D1, A-TEST-1.K2, A-TEST-1.K3, SRC-29#p7]
constrained_by: [A-TEST-1, A-REND-1]
requires: [R-APP-906]
hash: adcdea02773a
pins: [specification@0.10.15]
refs: [A-REND-1, A-TEST-1]
---

C1: A-TEST-1 MUST save a PNG of the whole window after each step, 1440 × 900 pixels at scale 1 with animations off, with the pixels of the 3D view taken from A-REND-1
C2: A-TEST-1 MUST compare the picture only with `tests/acceptance/baselines/<os>/<tutorial>.<nn>.png` of the same operating system
C3: A-TEST-1 MUST fail a step when more than 0.1% of pixels, or more than 64 pixels of one 32 × 32 square, differ by more than 8 of 255 in any channel, or when the sizes differ
C4: A-TEST-1 MUST keep the new picture, the baseline and a difference picture when a step differs, and offer them as downloads of the CI run
C5: A-TEST-1 MUST report a step without a baseline as `not accepted`, keep its picture, and not fail the step for that reason
C6: A-TEST-1 MUST write baselines only through `tools/baselines.py accept <step> --os <os> --from <folder>`
C7: A-TEST-1 MUST refuse to accept a step whose state checks failed
C8: A-TEST-1 MUST describe the accept command in the README of the code repository
C9: A-TEST-1 MUST report a step as `not comparable`, keep its picture, and not fail the step for that reason, when its baseline was taken with another Qt version, graphics device or font
V1: Shifting one toolbar button by 10 pixels fails the step and leaves three pictures; the first run without baselines passes and lists every step as not accepted
