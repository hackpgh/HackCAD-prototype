**Requirement.** A printed page goes to the machine with the files. It is made from the same data as the files, so the two cannot disagree.

- The drawing engine must make a sheet with the project, the machine, the file names, the blank, the zero marked on a picture of the blank, the numbered steps, the flip sentence, the bits with drawer, speed and stick-out, and the run times.
- The drawing engine must state how much free space is needed from zero in +X, -X, +Y, -Y, +Z and -Z, with the note that HackCAD cannot check where the blank sits on the machine.
- The drawing engine must include the safety check: eye and ear protection, clamps clear of the path, emergency stop within reach, another person present for a first run, and for a spindle switched by hand, when to switch it.
- The drawing engine must describe the steps for the file mode that was posted, including when Z is touched off or measured again.
- The drawing engine must mark a sheet for dry-run files with DRY RUN, and must not print a sheet for a job that cannot be posted.
- The drawing engine must fit two setups and eight bits on one Letter or A4 page at a text size of at least 9 pt, and must number the pages if more are needed.
- The drawing engine must add for a job with an isolation the checks of a circuit board: the blank flat and measured, dust extraction and a mask, and the nets tested with a meter afterwards.

**Rationale.** The sheet "carries the whole procedure to the machine on one page" (SRC-20#p28). The free space matters because software can check the size of a job but not its position. The text size and the limit of eight bits are assumed.

**As built.** The sheet is drawn by the app window from the answer of the G-code post, and its preview is the page that is printed. The pictures become smaller before a second page is begun. The sheet names the files that were saved last; before that it says that they are not saved yet. That the pins need the most room below the zero is checked in the core. The checks of a circuit board stand in a box of their own, so that the page of every other job stays as it is (#100).

**Verification.** GoogleTest reads the generated PDF's text. A manual test has another member follow the sheet. Someone who has not seen the screen can run both sides from the sheet.
