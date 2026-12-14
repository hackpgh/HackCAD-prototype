**Problem.** Wrong G-code can crash a machine or injure someone (SRC-15#p56). A first-time file that goes straight to cutting is a known problem (SRC-20#p27), and machines in the space change bits in different ways (SRC-31).

**Change.** HackCAD refuses to write G-code it has not checked, writes files that explain themselves, starts new members with a run in air, and treats each machine's bit changes as part of that machine's profile. When a profile is incomplete, it does not guess: it does not post.

**What it covers.**

- Output is generic RS-274 G-code, with differences between controllers kept in template files (CM-8, Must).
- Posting is blocked while the simulation shows a problem, is missing, or is out of date, and there is no way round the block (CM-8, Must).
- Every file starts with a readable summary of the tools, setup, stock, zero, units and flip (SRC-15#p56, Must).
- A dry run raises the whole job so that it cuts air, and is on by default for a member's first job on each machine (UF-34, Should).
- How a job is divided into files and how bits are changed follow the machine: one file per setup with the changes inside it, or one file per tool (SRC-31, Must).
- Around every bit change the tool is clear of the work, the spindle is stopped, and no tool length is carried over (SRC-31, Must).
- A one-page setup sheet goes with the files (SRC-20#p25, Must).

**Done when.**

- The router table top posts two files, one per setup, each headed with the stock, zero, tools and flip (SRC-20#p24, step 22) (UC-1).
- A job with any simulation finding writes no file and lists every reason with the operation it belongs to (UC-2).
- On a member's first job on a machine, the dry run is already on, and the posted tool never goes lower than 10 mm above the blank and its clamps (UC-1).
- A machine profile without its travel or its bit-change commands cannot be posted to, and the member is told which values are missing (UC-2).
- On a machine that changes bits during a job, each side is one file; on a machine that cannot, each bit is one file, numbered in running order (UC-3).
- The printed setup sheet shows both setups, the step order, the bits with their drawers, the zero, the flip direction and a safety check on one page (SRC-20#p25, step 23) (UC-1).
- The first run of every new kind of job is made in air at the space with a member present before anything is cut (SRC-29#p9) (UC-1).

**Note.** The Genmitsu runs the space's own controller software, with a bitsetter that measures the bit again after each change (SRC-31). The command it expects, and whether the G-code or the controller starts the measurement, are not yet known. Its profile cannot post until they are.
