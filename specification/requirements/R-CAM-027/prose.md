**Requirement.** A dry run is the real job, raised so far that the bit only cuts air, with the spindle off. It stays on by default until the member has said that a dry run went well on that machine.

- The G-code post must raise every Z coordinate of a dry run by one fixed amount: the deepest cut, plus the height of the highest workholding above the stock, plus 10 mm, so that the lowest point is at least 10 mm above both.
- The G-code post must not write any spindle start in a dry run, and must tell the member to leave the spindle off where it is switched by hand.
- The G-code post must keep the bit changes, the X and Y movements and the feeds of the real job in a dry run.
- The G-code post must start a dry-run file with the comment DRY RUN, and must end a dry-run file's name with -DRYRUN.
- The profile store must keep, for each member and each machine, whether a dry run has been confirmed, and must turn dry run on by default until that member has confirmed one there.
- The profile store must forget the confirmation when anything in the machine's profile changes that changes what a file does: travel, axis directions, scales, units, file mode, template and controller, spindle, speeds and feeds, probe, how Z is set and measured, and tapping.
- The G-code post must apply all posting checks to a dry run, including the Z travel from the zero point up to the raised safe height, and must refuse a dry run that does not fit, with both values.
- The app window must ask before a first job is posted with dry run off, with Keep dry run as the default answer, and must not let Enter or Escape choose to cut.

**Rationale.** Today a first file goes straight to cutting (UF-34, SRC-20#p27). The first runs at the space are made in air with a member present (SRC-29#p9). The spindle is off as in the air-cut test (SRC-16#p27). "First job" is **assumed** to last until the member confirms a dry run, because saving a file does not show that it was run. The 10 mm is taken from the air-cut test.

**As built.** The confirmation is kept in the settings of the member on this computer. The check box for it is there only after dry-run files were saved for the machine as it is now, and it asks for a run that the member watched. An answer to the question counts only while the dialog is open. The profile is compared as a whole, so that a value added later counts too. Only its name, its sources and what is there to plan with, such as the acceleration, are left out.

**Verification.** GoogleTest checks heights and commands with the separate interpreter. Qt Test checks the defaults and the keys. The manual test watches a run over a blank. The lowest point of a dry run's path is 10 mm above the blank, and no command starts the spindle.
