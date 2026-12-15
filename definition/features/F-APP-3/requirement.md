---
id: F-APP-3
title: Problem reports from inside the app
status: active
version: 0.2.0
rev: 0
page: FEAT.APP
slot: features
order: 3
source: [SRC-17#p8, SRC-29#p8, SRC-29#p9, SRC-17#p12]
requires: [F-TYPE-3]
hash: 1170e2024116
pins: [definition@0.4.0]
---

G1: A tester at HackPGH can report a problem in under a minute, and the report reaches the issue list the same day.
C1: A tester can send a title and notes as a text report without leaving the app. Must.
C2: The app adds the version and build, operating system, graphics card and driver, and active workspace. Must.
C3: The tester sees exactly what will be sent before sending it. Must.
C4: A report becomes an issue labelled `tester-report` in `hackpgh/HackCAD-prototype`; the repository can be changed by configuration. Must.
C5: Each tester uses their own access token, kept in the operating system's credential store and never in a file. Must.
C6: Reporting is offered only to members who have set up a token. Must.
AC1: Sending a report creates one issue whose title, text and label match what the preview showed (UC-1).
AC2: With no token set, nothing in the app offers to report a problem (UC-2).
AC3: A failed send keeps the title and notes, says why in plain words and can be tried again (UC-1).
AC4: The token appears in no file, log or report that the app writes (UC-2).
N1: Attachments and a relay server that removes the per-tester token come later (SRC-29#p8).
