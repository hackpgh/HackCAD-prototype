**Requirement.** Before 1.0, every step of all nine tutorials has a script, and each tutorial runs in one go from the start screen to its last step on macOS, Linux and Windows. That is 175 numbered steps: S1 mill stand 18, S2 camera slider 23, S3 router table 23, S4 cast frame 18, S5 coffee table 18, S6 handheld 23, S7 bins 16, S8 flying toaster 24, S9 night light 12; and the extra KiCad step 2b of S6. Earlier stages used simple stand-in shapes where a library part did not exist yet; the full runs use the real library parts. Things a script cannot do, such as printing, milling and soldering, are checked by the files the app makes.

Where the finished app differs from a tutorial on purpose, the script follows the app, and the difference is recorded in the requirement or design item it belongs to.

**Rationale.** "All nine tutorials end to end on three systems" is the gate for release 1.0 (SRC-29#p4). Single steps passing from saved results is not enough, because faults build up along a long project.

**Verification.** A list compares the scripts with the steps, and the full runs pass on the three systems without a retry.
