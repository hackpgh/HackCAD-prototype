---
requirement: R-VIEW-001
title: Draw the model in the window
status: partial
version: 0.4.3
date: 2026-12-14
issue: 8
---

# R-VIEW-001 — Draw the model in the window

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.4.3 | 2026-12-14 | partial | #8 | Save and Save as are in the menu and work while the 3D view cannot draw, so C6 is met. Not met: C1 under Wayland, where a picture is shown instead (C8) | [3D view](../narrative/architecture/viewport.md) |
| 0.4.3 | 2026-12-14 | partial | #6 | Renderer on Dawn (src/render), Viewport widget, scene kept in step with the core's events, restart after a lost device, message without graphics, pictures off-screen. Passed on macOS, Windows and Linux (the last two drawing with the processor). Windows uses its own shader compiler, d3dcompiler_47.dll. Not met: C1 under Wayland, where a picture is shown instead (C8); C6 has saving but no Save command in the menu yet | [3D view](../narrative/architecture/viewport.md) |
| 0.4.3 | 2026-12-14 | partial | #6 | Renderer on Dawn (src/render), Viewport widget, scene kept in step with the core's events, restart after a lost device, message without graphics, pictures off-screen. Passed on macOS; Linux and Windows not run yet. Not met: C1 under Wayland, where a picture is shown instead (C8); C6 has saving but no Save command in the menu yet | [3D view](../narrative/architecture/viewport.md) |
