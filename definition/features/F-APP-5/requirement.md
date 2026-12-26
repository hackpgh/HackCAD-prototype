---
id: F-APP-5
title: Installers, offline use, accessibility, localisation
status: active
version: 0.11.2
rev: 4
page: FEAT.APP
slot: features
order: 5
source: [SRC-15#p57, SRC-15#p58, SRC-17#p10, SRC-16#p8, SRC-16#p10, SRC-16#p34, SRC-16#p35, SRC-34]
requires: [F-APP-1]
hash: 202d5f2ab649
refs: [UC-1, UC-2, UC-3]
pins: [definition@0.12.1]
---

G1: Any member or makerspace can install HackCAD for free and use it fully, whatever their computer, network, language or abilities.
C1: Signed installers exist for Windows 10/11 (x64, arm64), macOS 13 or later (universal) and Linux x64 and arm64 (AppImage, Flatpak, .deb). Must.
C2: Everything works without a network or an account, and nothing is sent unless the member asks for it. Must.
C3: The app is usable on an 8 GB computer with integrated graphics, such as a five-year-old lab PC. Must.
C4: Every action can be done from the keyboard, and panels and values are announced to screen readers. Must.
C5: The interface scales from 100 to 200 %, has light, dark and high-contrast themes, and never uses colour alone to carry meaning. Must.
C6: All wording can be translated; English ships first. Must.
C7: Library and update packages are signed, and templates hold data only, never scripts. Must.
C8: Text is readable on any display, including high-density laptop screens, without changing the scale: never smaller than the system's own standard sizes, and clear even on tools that cannot be used at the moment. Must.
AC1: On a clean computer with each supported system, the installer runs without a security warning and a project can be created (UC-1).
AC2: With the network disconnected, all nine tutorial scenarios can be completed except sending a problem report (UC-1).
AC3: On the hardware floor the app shows an empty project in under 3 seconds, and a model of 500,000 triangles turns at 60 frames per second (UC-1).
AC4: A member can create a project, draw, push-pull and save using only the keyboard (UC-2).
AC5: At 200 % scale in a 1280 × 800 window no control is cut off or unreachable, by scrolling or collapsing where needed; this holds with the letters up to three times as wide as usual, where the window stays at most 1280 px wide, the search field becomes an icon whose tooltip names it and its shortcut, tab names are shortened with a tooltip giving the whole name, and every target is at least 24 × 24 px (UC-2).
AC6: A changed or unsigned library or update package is refused with a reason (UC-3).
AC7: On a high-density laptop screen at 100 % scale, the tool names above the viewport are at least the size of the system's standard control text, and the names of tools that cannot be used yet keep a contrast of at least 4.5:1 (SRC-34) (UC-2).
AC8: Each release package is made by one command from a build, holds the app, its libraries, a licence text for every library with where to get its source and an install note, comes with a SHA256SUMS file, and starts when unpacked on its own in another folder; a pre-release is published only when every build and test passes (UC-1).
N1: Releases 0.1 to 0.3 are unsigned test builds; signing starts with the beta.
