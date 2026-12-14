**Requirement.** What differs between controllers (how a file starts, how it ends, how a bit is changed, how a probe is used) is kept in a template file. Templates hold text with named places, and no program code. Each G-code file begins with a summary that a person can read.

- The profile store must read a template as data with these blocks: start, end, spindle start, spindle stop, bit change, probe, and the file's extension, and must report a template with an unknown block or an unknown named place as invalid, with the line number.
- The profile store must allow only these named places: tool number, tool name, spindle speed, safe height, program name, units and wait time.
- The profile store must refuse a template whose start, end or spindle block moves X or Y, or in which any block changes units, or changes to incremental distance without changing back within the same block.
- The profile store must ship a generic RS-274 template that uses only G0, G1, G2, G3, G4, G17, G20, G21, G54, G90, G94, M0, M3, M5 and M2, and must not use canned drilling cycles or M6 in it.
- The G-code post must start every file with comments that give: the project and job, the setup and file number, the machine, the units, the stock's size, the zero in words, the flip sentence where there is one, each tool's number, name, drawer and speed, the dry-run state, the run time, the date and HackCAD's version.
- The G-code post must turn project names, tool names and every other text from the member into plain ASCII without round brackets, semicolons, percent signs or line breaks before writing them into a comment.
- The G-code post must keep every line at 70 characters or less.

**Rationale.** Templates hold data only, as library items do (SRC-15#p58). The space's machines accept generic G-code (SRC-15#p55). The generic template leaves out canned cycles and M6 because many small controllers reject them. A project name such as "top) G0 Z-50" must not become a command. The length limit suits controllers with an 80-character line; it and the list of commands are assumed.

**Verification.** GoogleTest covers valid and invalid templates, the summary's contents and hostile names. A machinist can tell from the first lines of a file which side, bits and zero it needs.
