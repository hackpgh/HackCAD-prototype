---
id: R-APP-015
title: Recent projects and starter templates
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 15
source: [F-APP-1.AC6, F-APP-1.C7, SRC-15#p38]
constrained_by: [A-UI-1, A-PROF-1]
design: [SCR-SHELL-01.E6, SCR-SHELL-01.E8, SCR-SHELL-01.S1, SCR-SHELL-01.S4, SCR-SHELL-01.I4]
requires: [R-TYPE-003]
hash: 7f486b654313
pins: [specification@0.12.6]
---

C1: A-UI-1 MUST list on the start screen and in File ▸ Open recent the member's last 10 projects, newest first, each with thumbnail, name, folder and last-opened date.
C2: A-UI-1 MUST mark a project whose file is missing as "File not found", with "Locate…" and "Remove from list", and MUST show the start screen without waiting for a slow or missing network drive.
C3: A-UI-1 MUST keep the list per member and show each file once, however it was reached.
C4: A-UI-1 MUST create a new, unsaved project from a template and leave the template unchanged.
C5: A-PROF-1 MUST provide the starter templates box, enclosure and bracket for every project type, plus the templates each type profile names.
C6: A-UI-1 MUST open a `.hackcad` file dropped on the start screen or passed by the system, such as by a double-click.
V1: With eleven projects opened, the list holds the last ten.
<!-- file: TC-1.md -->
---
id: TC-1
title: The list
verifies: [C1, C3]
---

Qt Test, shell.

**Given** a new member profile, and projects p1 to p11 opened in order, with p5 opened a second time at the end through a different path to the same file.
**When** the start screen is shown.
**Then** it lists 10 projects: p5 first, then p11, p10, p9, p8, p7, p6, p4, p3 and p2; another member's profile on the same computer lists none.
<!-- file: TC-2.md -->
---
id: TC-2
title: Missing files and slow drives
verifies: [C2]
---

Qt Test, shell, with a file layer that answers for one folder only after 10 s.

**Given** a recent list with one deleted file and one on the slow folder.
**When** the start screen opens; then "Locate…" is used to pick the moved file.
**Then** the screen is usable within 1 s; the deleted one reads "File not found"; the slow one shows its name without a thumbnail until it answers; and the located file opens and its entry is corrected.
<!-- file: TC-3.md -->
---
id: TC-3
title: Templates and dropped files
verifies: [C4, C5, C6]
---

Qt Test, shell.

**Given** the start screen with Woodworking selected.
**When** "Box" is clicked with the name "crate" and inches; the project is changed and closed without saving; "Box" is clicked again; then a file is dropped on the start screen.
**Then** "crate" opens unsaved in inches; the second one has the original size; "Box", "Enclosure", "Bracket" and "Bookshelf" are offered; and the dropped project opens.
<!-- file: prose.md -->
**Requirement.** The start screen and File ▸ Open recent list the member's last 10 projects (number assumed), newest first, with thumbnail, name, folder and date. A missing file is marked "File not found" and can be located or removed. The start screen never waits for a slow or disconnected network drive. The list belongs to the member, and each file appears once. Starter templates (box, enclosure and bracket, plus those of the project type, such as a bookshelf) open as new, unsaved projects, so the template itself never changes. A `.hackcad` file can be opened by dropping it on the start screen or by double-clicking it.

The gallery of published sample projects beside these belongs to F-LIB-3.

**Rationale.** Most sessions continue earlier work, and a template is a friendlier start than an empty window (SRC-15#p38).

**Verification.** Qt Test on the start screen.
