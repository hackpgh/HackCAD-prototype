---
id: F-CAM-5
title: Safe G-code posting
status: active
version: 0.2.0
rev: 0
page: FEAT.CAM
slot: features
order: 5
source: [SRC-15#p34, SRC-15#p54, SRC-15#p56, SRC-15#p26, SRC-16#p25, SRC-16#p26, SRC-20#p24, SRC-20#p25, SRC-21#p14, SRC-29#p9, SRC-31]
requires: [F-CAM-4]
hash: 33c735783204
---

G1: Nothing reaches a machine until it has been checked, and a first run cuts air.
C1: Output is generic RS-274 G-code, with differences between controllers kept in template files (CM-8, Must).
C2: Posting is blocked while the simulation shows a problem, is missing, or is out of date, and there is no way round the block (CM-8, Must).
C3: Every file starts with a readable summary of the tools, setup, stock, zero, units and flip (SRC-15#p56, Must).
C4: A dry run raises the whole job so that it cuts air, and is on by default for a member's first job on each machine (UF-34, Should).
C5: How a job is divided into files and how bits are changed follow the machine: one file per setup with the changes inside it, or one file per tool (SRC-31, Must).
C6: Around every bit change the tool is clear of the work, the spindle is stopped, and no tool length is carried over (SRC-31, Must).
C7: A one-page setup sheet goes with the files (SRC-20#p25, Must).
AC1: The router table top posts two files, one per setup, each headed with the stock, zero, tools and flip (SRC-20#p24, step 22) (UC-1).
AC2: A job with any simulation finding writes no file and lists every reason with the operation it belongs to (UC-2).
AC3: On a member's first job on a machine, the dry run is already on, and the posted tool never goes lower than 10 mm above the blank and its clamps (UC-1).
AC4: A machine profile without its travel or its bit-change commands cannot be posted to, and the member is told which values are missing (UC-2).
AC5: On a machine that changes bits during a job, each side is one file; on a machine that cannot, each bit is one file, numbered in running order (UC-3).
AC6: The printed setup sheet shows both setups, the step order, the bits with their drawers, the zero, the flip direction and a safety check on one page (SRC-20#p25, step 23) (UC-1).
AC7: The first run of every new kind of job is made in air at the space with a member present before anything is cut (SRC-29#p9) (UC-1).
N1: The Genmitsu runs the space's own controller software, with a bitsetter that measures the bit again after each change (SRC-31). The command it expects, and whether the G-code or the controller starts the measurement, are not yet known. Its profile cannot post until they are.
<!-- file: prose.md -->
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
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Post a first job and run it in air
---

**Actor:** Member with a clean simulation, at a machine for the first time.

**Precondition:** The machine's profile is complete; the job has no findings.

**Goal:** Get files that are safe to try.

**Outcome:** Dry-run files and a setup sheet are saved; the member sees the motion without cutting.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Be stopped from posting an unsafe job
---

**Actor:** Member whose job or machine profile has a problem.

**Precondition:** A finding exists, the simulation is old, or the profile is incomplete.

**Goal:** Learn what must be fixed.

**Outcome:** No file is written, and every reason is listed with where to fix it.
<!-- file: usecases/UC-3.md -->
---
id: UC-3
title: Run a job with several bits
---

**Actor:** Member using a machine with or without bit changes during a job.

**Precondition:** The job uses two or more bits.

**Goal:** Get files that match how this machine changes bits.

**Outcome:** The files are divided to suit the machine, and each change is made clear of the work with the spindle stopped.
