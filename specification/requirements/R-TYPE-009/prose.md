**Requirement.** Guided mode is on for anyone without a stored setting. G, the Help menu or Settings turns it on or off at once. The setting, hint progress, theme, scale, language, navigation and toolbar choices are stored in the member's profile folder. This can be a folder on the network drive, so that it follows the member between lab computers; otherwise it is the system's normal per-user folder. If the network folder is missing, a local copy is used and changes are written later, the newest one winning (assumed). Nothing of this goes into project files. Guided mode changes only hints, step cards and two defaults (toolbar pictures and dimension style). Tools and results are the same either way.

The setting itself is needed from the first stage, because dimension styles and the picture toolbar follow it. The teaching content comes later (R-APP-016, R-TYPE-013, R-TYPE-014).

**Rationale.** Lab computers are shared; one member's progress must not change another's screen (SRC-16#p11).

**Verification.** Qt Test with temporary profile folders.
