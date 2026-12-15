---
id: F-APP-5
title: Installers, offline use, accessibility, localisation
status: active
version: 0.2.0
rev: 0
page: FEAT.APP
slot: features
order: 5
source: [SRC-15#p57, SRC-15#p58, SRC-17#p10, SRC-16#p8, SRC-16#p10, SRC-16#p34, SRC-16#p35]
requires: [F-APP-1]
hash: 6e2b57eb93c0
---

G1: Any member or makerspace can install HackCAD for free and use it fully, whatever their computer, network, language or abilities.
C1: Signed installers exist for Windows 10/11 (x64, arm64), macOS 13 or later (universal) and Linux x64 and arm64 (AppImage, Flatpak, .deb). Must.
C2: Everything works without a network or an account, and nothing is sent unless the member asks for it. Must.
C3: The app is usable on an 8 GB computer with integrated graphics, such as a five-year-old lab PC. Must.
C4: Every action can be done from the keyboard, and panels and values are announced to screen readers. Must.
C5: The interface scales from 100 to 200 %, has light, dark and high-contrast themes, and never uses colour alone to carry meaning. Must.
C6: All wording can be translated; English ships first. Must.
C7: Library and update packages are signed, and templates hold data only, never scripts. Must.
AC1: On a clean computer with each supported system, the installer runs without a security warning and a project can be created (UC-1).
AC2: With the network disconnected, all nine tutorial scenarios can be completed except sending a problem report (UC-1).
AC3: On the hardware floor the app shows an empty project in under 3 seconds, and a model of 500,000 triangles turns at 60 frames per second (UC-1).
AC4: A member can create a project, draw, push-pull and save using only the keyboard (UC-2).
AC5: At 200 % scale no control is cut off or unreachable (UC-2).
AC6: A changed or unsigned library or update package is refused with a reason (UC-3).
N1: Releases 0.1 to 0.3 are unsigned test builds; signing starts with the beta.
<!-- file: prose.md -->
**Problem.** Lab computers are old, shared and sometimes offline. Members use Windows, macOS and Linux, and some rely on a keyboard, a screen reader or large text. A free tool that fails any of them is not free for everyone.

**Change.** HackCAD installs from signed packages on Windows 10/11 (x64 and arm64), macOS 13 or later (universal) and Linux (AppImage, Flatpak and .deb, for x64 and arm64). It needs no network and no account, and sends nothing unless the member asks it to. It runs on 8 GB of memory with integrated graphics. Every action works from the keyboard. Panels, values and results are announced to screen readers. The interface scales from 100 to 200 %, has light, dark and high-contrast themes, and pairs every colour with a shape, line style or icon. All wording can be translated, with English first. Library and update packages are signed, and templates contain data only.

Releases 0.1 to 0.3 are unsigned test builds. Signed installers come with the beta.

**Done when.** Each installer runs on a clean computer without a warning; the tutorials work offline; the app starts in under 3 seconds and turns a 500,000-triangle model at 60 frames per second on the hardware floor; a part can be made with the keyboard alone; nothing is cut off at 200 %; and a tampered package is refused.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Install on a lab computer
---

**Actor:** Space admin. **Precondition:** A five-year-old computer with 8 GB of memory, possibly offline.

**Goal:** Give members a working HackCAD without accounts or an internet connection.

**Outcome:** HackCAD starts and works fully on that computer.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Work with the keyboard and large text
---

**Actor:** Member with limited vision or mobility. **Precondition:** HackCAD is installed.

**Goal:** Model a part without a mouse, at a readable size.

**Outcome:** The part is finished and every control could be reached and read.
<!-- file: usecases/UC-3.md -->
---
id: UC-3
title: Update the shared library safely
---

**Actor:** Space admin. **Precondition:** A library or update package has been downloaded.

**Goal:** Install it knowing it is genuine.

**Outcome:** A genuine package is installed; a changed one is refused and nothing is altered.
