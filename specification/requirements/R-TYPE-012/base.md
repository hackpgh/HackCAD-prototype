---
id: R-TYPE-012
title: One picture per tool
status: active
version: 0.2.0
rev: 0
page: REQ.TYPE
slot: reqs
order: 12
source: [F-TYPE-5.AC1, F-TYPE-5.C4, SRC-15#p33, SRC-16#p9, SRC-16#p33, SRC-28#p22]
constrained_by: [A-UI-1, A-REND-1, A-BLD-1]
design: [SCR-SHELL-05.E3, SCR-SHELL-03.E2]
requires: [R-TYPE-006]
hash: b208ff6d8202
pins: [specification@0.10.28]
---

C1: A-UI-1 MUST take a tool's picture, name and description from one entry in the tool register, and use it in the toolbar, hover cards, command search and menus.
C2: A-BLD-1 MUST generate the pictures of tools that make or change solids with the app's off-screen renderer, from a small sample model per tool, showing before and after with the changed part in orange.
C3: A-BLD-1 MUST use SVG drawings kept in the repository for all other tools.
C4: A-BLD-1 MUST fail the build when a registered tool has no picture, or no description of three to five words.
C5: A-UI-1 MUST show pictures sharply at 100 % to 200 % and readably in every theme.
C6: A-BLD-1 MUST NOT use the tutorial or reference-guide images.
V1: The same image is found in all four places for each tool.
<!-- file: TC-1.md -->
---
id: TC-1
title: Complete and from one source
verifies: [C1, C4, C6]
---

Qt Test, shell, plus the build check.

**Given** the tool register, and a copy with one picture removed and one description of seven words.
**When** the build check runs on both, and each tool's image is read in the toolbar, hover card, search and menu.
**Then** the register passes; the copy fails and names both tools; the four images of each tool come from the same asset; and no asset has the checksum of a tutorial image.
<!-- file: TC-2.md -->
---
id: TC-2
title: Generated pictures
verifies: [C2, C3]
---

CI script.

**Given** a clean build.
**When** the picture step runs twice.
**Then** every tool marked as solid has a rendered image with at least 1 % orange pixels in its "after" half; the two runs give identical files on the same system; and every other tool has an SVG from the repository.
<!-- file: TC-3.md -->
---
id: TC-3
title: Sharp and readable
verifies: [C5]
---

Qt Test, shell.

**Given** the toolbar with pictures at 100 % and 200 % in the three themes.
**When** each is captured.
**Then** the images are drawn from sources at least as large as their size on screen, and the outline-to-background contrast is at least 3:1.
<!-- file: prose.md -->
**Requirement.** Each tool has one entry with its picture, name and a description of three to five words ("Round an edge"). The toolbar, hover cards, command search and menus all use that entry. For tools that make or change solids, the picture is produced by the app's own off-screen renderer from a small sample model: before and after, with the changed part in orange. All other tools, such as constraints or the Wire tool, use simple SVG drawings kept in the repository. The build fails if a tool lacks a picture or a description of the right length. Pictures stay sharp from 100 to 200 % and readable in each theme.

The design document takes pictures from the reference guide's renderer (UF-110). That renderer is not in the repository, so the app's renderer was chosen instead; no tutorial image is used.

**Rationale.** A picture learned in one place then helps everywhere, and generated pictures cannot go out of date.

**Verification.** A build check and Qt Test.
