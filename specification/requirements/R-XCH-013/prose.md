**Requirement.** Export profiles are data files. Each has a default format, the layer name, colour and line width for cut, score and engrave, and a kerf. The space can add or replace them in its shared folder. The shipped "HackPGH laser" profile uses DXF with the layers CUT (red), SCORE (blue) and ENGRAVE (black), hairlines of 0.025 mm and no kerf. "Plain" uses the same names in black. HackCAD proposes Cut for outlines and holes and Engrave for engraved text and inner sketch lines, and the member can change each one. Choices are remembered for the project.

The layer names, colours and line width are assumed: the sources say that the laser expects certain ones, but not which. They must be checked with HackPGH's laser software; changing them is an edit of one data file. The laser profile is a Could item (UF-09).

**Rationale.** In the mill stand tutorial one file holds the cuts and the engraving, and the laser operator should not have to sort them (SRC-23#p17, step 16).

**Verification.** GoogleTest with the panel, and a real cut.

**As built (#71).** The built-in profiles are `data/cutting/hackpgh-laser.json` and `plain.json`; a space adds or replaces them with `.json` files in the `cutting` folder of its shared folder, read on a background thread for a short time, and a faulty file is skipped and named in the profile's tip. Open lines that have a gap are proposed Cut, because they were meant to close; other open lines are proposed Engrave wherever they lie, and engraved recesses of a face Engrave. The choices are kept in the app's settings on this computer, for each project file and each face or sketch, not in the project; the profile of the last cutting file of any project is proposed for a project that has none.
