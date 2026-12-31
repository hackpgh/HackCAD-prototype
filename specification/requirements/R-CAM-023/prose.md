**Requirement.** HackCAD writes G-code only when every check passes. The check is made in the core each time files are requested. There is no setting, no shortcut and no administrator option that skips it, and a refusal writes nothing at all.

- The G-code post must refuse to post unless a complete simulation exists whose fingerprint equals the job's current inputs.
- The G-code post must refuse to post any setup of a job while the simulation of any of its setups holds a finding of any kind.
- The G-code post must refuse to post to a machine profile that is not Ready, and must name every value that the profile is missing.
- The G-code post must refuse to post when any operation has no tool, needs a bit, has no path, or is marked as a problem.
- The G-code post must refuse to post when any feed, plunge or spindle speed is not a finite number greater than zero, or is beyond the machine's limit at the time of posting.
- The G-code post must refuse to post when a pin check has failed or a grip warning has not been confirmed.
- The G-code post must make these checks itself on every request, whoever calls, and the core's interface must not offer a parameter that skips a posting check.
- The G-code post must return all reasons at once, each with a code, one plain sentence, and its setup, operation or profile value, and must not create, change or delete any file when it refuses.
- The app window must show every reason with a button that opens the place to fix it, and must leave out Save files while any reason exists.
- The G-code post must remember the fingerprint of the posted job, and the app window must say that the files no longer match when the job changes.
- The app window must name, before and after saving, the files of earlier posts of the job that are still there and that this post does not replace. It must warn not to run those that no longer match, and must not delete them.

**Rationale.** Wrong G-code can injure someone or crash a machine (SRC-15#p56), so this is the most important requirement in the CAM area. The check is in the core, because a button that is greyed out protects only that button. All reasons are listed together so that members do not fix one, try again and meet the next.

**As built.** A post always makes the files of the whole job. A number above the machine's limit does not reach the post: the path is planned with the lower limit, and the lower limit makes the simulation old. Besides the checks above, a job is refused for a setup in which nothing is cut, for a blank whose thickness at a cut is not certain, for a thread that the machine cannot cut, for a template that cannot be used and for a machine that is no longer there. What was posted is remembered on this computer for a project that has a file, and otherwise while the project is open. That goes for every file of the earlier posts too: when a job that had three files gets two, the third is named until somebody deletes it. A file that was moved, renamed or posted on another computer is not known.

**Verification.** GoogleTest has one refusing case for every reason, checks combinations, and calls the C interface directly. Each test also compares the output folder before and after. Qt Test checks the dialog. For each reason there is a job that is refused for it, and the folder is unchanged afterwards.
