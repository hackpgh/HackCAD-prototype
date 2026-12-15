---
id: UXR-SHELL-004
title: Size, density and motion
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
serves: [F-APP-5]
satisfies: [F-APP-5.AC5]
source: [SRC-16#p10, SRC-16#p35]
hash: 94f73e1f140f
pins: [definition@0.2.0]
---

C1: The app MUST use the system font at 13 px for body text, 11.5 px for secondary text and 15 px for panel titles, with tabular figures for numbers, at 100 % scale.
C2: Viewport dimensions MUST be 12 px text on a halo.
C3: The smallest supported window MUST be 1280 × 800, and side panels MUST collapse to icon rails below 1440 px.
C4: Hit targets MUST be at least 24 × 24 px.
C5: Every focused control MUST show a visible focus ring.
C6: When the system asks for reduced motion, camera moves MUST cut and playback MUST step.
V1: Layout tests at 1280 × 800, at 100 % and 200 %, in each theme, find nothing cut off or overlapping.
<!-- file: prose.md -->
These sizes apply to every screen in every area.
