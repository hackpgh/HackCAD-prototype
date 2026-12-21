---
id: R-FEAT-035
title: Combine bodies in a part
status: active
version: 0.14.5
rev: 1
page: REQ.FEAT
slot: reqs
order: 35
requires: [R-HIST-004, R-FEAT-009]
source: [F-FEAT-6.AC6, F-FEAT-6.C3]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, M-BODY-1, M-PART-1]
design: [SCR-MODEL-11.E10]
hash: 4a71d8198c44
pins: [specification@0.19.16]
refs: [A-EVAL-1]
---

C1: A-EVAL-1 MUST keep any number of separate bodies in a part, each with a lasting ID, name, material and visibility.
C2: A-EVAL-1 MUST join a body with one or more others, cut them from it, or keep the common volume, as a step.
C3: A-EVAL-1 MUST keep the ID, name and material of the first body for the result, and remove the others unless Keep the other bodies is on.
C4: A-EVAL-1 MUST return an error when bodies to be joined do not touch, or when a cut or intersect leaves nothing.
C5: A-EVAL-1 MUST join bodies that touch on a face, and refuse those that touch only along an edge or in a point.
V1: Volumes of two overlapping blocks are compared for all operations.
