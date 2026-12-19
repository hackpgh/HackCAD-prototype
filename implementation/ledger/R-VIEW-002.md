---
requirement: R-VIEW-002
title: Move the camera
status: partial
version: 0.19.4
date: 2026-12-19
issue: 267
---

# R-VIEW-002 — Move the camera

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.19.4 | 2026-12-19 | partial | #267 | With no key held, a two-finger drag that begins sideways pans, following the fingers both ways until its momentum ends, and one that begins up or down zooms (a tie pans); a sideways wheel notch, or Shift + wheel on macOS, pans by a tenth of the view's width; Settings names the table Mouse and trackpad and lists scrolling up and down and sideways. Not met in full: C3 where the system reports no phases of a two-finger drag (Alt then turns only about the vertical); C12, C16, C18 and the left-drag rows of C13 come with #268. Tested with made events, not with a real trackpad or tilt wheel | [3D view](../narrative/architecture/viewport.md), [Units and project types](../narrative/architecture/units-and-types.md) |
| 0.9.0 | 2026-12-15 | partial | #163 | The projection button is a picture in the row under the corner widget: a box in perspective or with parallel edges; what it does is as before. Still not met in full: C3, where the system reports no phases of a two-finger drag, Alt turns the view only about the vertical | [3D view](../narrative/architecture/viewport.md) |
| 0.9.0 | 2026-12-15 | implemented | #163 | The projection button is a picture in the row under the corner widget: a box in perspective or with parallel edges; what it does is as before | [3D view](../narrative/architecture/viewport.md) |
| 0.8.7 | 2026-12-15 | partial | #153 | A pan or orbit that begins just beside the model takes hold of the edge or corner in reach, at its depth, instead of the model's centre; before, the edge slid away from the pointer by about a tenth of the drag. Not met in full: C3, where the system reports no phases of a two-finger drag, Alt turns the view only about the vertical. Tested with made events, not with a real trackpad or wheel | [3D view](../narrative/architecture/viewport.md) |
| 0.8.2 | 2026-12-15 | partial | #152 | Scrolling zooms at the pointer, with Option (Alt) it orbits and with Control it pans, by wheel and by two fingers, in both styles; one gesture keeps its move until its momentum has run out; Option (Alt) and left drag act as the middle button; Settings lists it all; Alt after scrolling does not open the menu bar. Not met in full: C3, where the system reports no phases of a two-finger drag, Alt turns the view only about the vertical. The macOS line names the Pan button, which comes with #153. Tested with made events, not with a real trackpad or wheel | [3D view](../narrative/architecture/viewport.md), [Units and project types](../narrative/architecture/units-and-types.md) |
| 0.4.3 | 2026-12-14 | partial | #7 | Orbit, pan and zoom by mouse and trackpad around the point under the pointer, seven views by key and view cube, perspective and orthographic, Zoom to fit with Shift+Z, and since #7 a setting for SketchUp or Fusion style (C2). Passed on macOS, Windows and Linux (the last two drawing with the processor); the setting on macOS only so far. Not met: C3 orbits with two fingers only where Qt reports the gesture, which is macOS | [3D view](../narrative/architecture/viewport.md) |
| 0.4.3 | 2026-12-14 | partial | #6 | Orbit, pan and zoom by mouse and trackpad around the point under the pointer, seven views by key and view cube, perspective and orthographic, Zoom to fit with Shift+Z. Passed on macOS, Windows and Linux (the last two drawing with the processor). Not met: C2 has both styles but no setting for members yet; C3 orbits with two fingers only where Qt reports the gesture, which is macOS | [3D view](../narrative/architecture/viewport.md) |
| 0.4.3 | 2026-12-14 | partial | #6 | Orbit, pan and zoom by mouse and trackpad around the point under the pointer, seven views by key and view cube, perspective and orthographic, Zoom to fit with Shift+Z. Passed on macOS; Linux and Windows not run yet. Not met: C2 has both styles but no setting for members yet; C3 orbits with two fingers only where Qt reports the gesture, which is macOS | [3D view](../narrative/architecture/viewport.md) |
