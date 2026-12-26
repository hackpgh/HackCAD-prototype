---
id: R-APP-015
title: Recent projects and starter templates
status: active
version: 0.21.1
rev: 1
page: REQ.APP
slot: reqs
order: 15
source: [F-APP-1.AC6, F-APP-1.C7, SRC-15#p38, F-APP-1.AC7]
constrained_by: [A-UI-1, A-PROF-1]
design: [SCR-SHELL-01.E6, SCR-SHELL-01.E8, SCR-SHELL-01.S1, SCR-SHELL-01.S4, SCR-SHELL-01.I4]
requires: [R-TYPE-003]
hash: 8227fb0fc062
pins: [specification@0.12.6]
refs: [A-PROF-1, A-UI-1]
---

C1: A-UI-1 MUST list on the start screen and in File ▸ Open recent the member's last 10 projects, newest first, each with thumbnail, name, folder and last-opened date.
C2: A-UI-1 MUST mark a project whose file is missing as "File not found", with "Locate…" and "Remove from list", and MUST show the start screen without waiting for a slow or missing network drive.
C3: A-UI-1 MUST keep the list per member and show each file once, however it was reached.
C4: A-UI-1 MUST create a new, unsaved project from a template and leave the template unchanged.
C5: A-PROF-1 MUST provide the starter templates box, enclosure and bracket for every project type, plus the templates each type profile names.
C6: A-UI-1 MUST open a `.hackcad` file dropped on the start screen or passed by the system, such as by a double-click.
V1: With eleven projects opened, the list holds the last ten.
