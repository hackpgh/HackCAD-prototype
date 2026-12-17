---
id: R-TYPE-008
title: Command search
status: active
version: 0.7.1
rev: 1
page: REQ.TYPE
slot: reqs
order: 8
source: [F-TYPE-3.AC5, F-TYPE-3.C5, F-TYPE-1.AC4, SRC-16#p4, SRC-16#p35, SRC-18#p30]
constrained_by: [A-UI-1]
design: [SCR-SHELL-03]
requires: [R-TYPE-006]
hash: 2746546f5fb1
pins: [specification@0.10.15]
refs: [A-UI-1]
---

C1: A-UI-1 MUST open command search with Ctrl/Cmd+K and from the search field, from every workspace.
C2: A-UI-1 MUST search the names, descriptions and alternative names of all tools of all types, and library items, settings and help topics, and update the results within 100 ms of each key.
C3: A-UI-1 MUST rank an exact name first, then names that begin with the text, then other matches; tools that can run now come before those that cannot.
C4: A-UI-1 MUST show each tool's shortcut, and the project type or workspace it belongs to when that is not the current one.
C5: A-UI-1 MUST run the chosen tool, opening its workspace first when needed, or say what must be selected.
C6: A-UI-1 MUST NOT change the project type or tool sets when a tool of another type is run.
C7: A-UI-1 MUST show the member's last five tools when nothing is typed, and "Browse all tools" when nothing matches.
V1: Every registered tool is found by its exact name in a project of each type.
