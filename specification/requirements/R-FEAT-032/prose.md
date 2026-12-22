**Requirement.** The member picks the part that moves and the part that stays, the number of turns and the travel. HackCAD builds a thin zigzag between them that is long enough not to close up at full travel, with the print-in-place gap (0.4 mm by default) to everything it does not touch. Lever, spring and wall become one body that prints in one go. The strip is two nozzle widths thick and the spring 10 mm wide by default (assumed). The preview shows it released and compressed. If there is not enough room, the missing length is named: "The spring needs 12 mm more room for this travel".

**Rationale.** No metal spring has to be bought or fitted (SRC-24#p9). How strongly it pushes depends on filament and print settings and is not calculated; the Test fit and a printed sample answer that.

**Verification.** Geometry checks on the released and the compressed spring, and one print.

**As built (#136).** The step is `spring` (`add_spring`, `edit_spring`); a travel must be given. The panel starts with 4 turns, as in TC-1, and 10 mm of travel: the documents give no defaults for these, so they are conservative choices of the build. The view `print_feature_sizes` gives the printer's nozzle, slip fit and print-in-place gap the panel suggests.

**Refused.** The panel shows the missing length of C5 as a red ghost and does not add the spring (C7).
