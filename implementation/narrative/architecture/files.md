---
title: Project files and recovery
---

# Project files and recovery

How a project gets into a `.hackcad` file, and what is kept beside it so that a crash loses nothing. It realizes A-FILE-1 and
the journal of A-DOC-1 as far as they are built, and implements R-APP-004 to R-APP-008.

## Who does what

```mermaid
flowchart TD
  api["hc_api.cpp"] --> session["core::Session<br/><small>one open project</small>"]
  session -->|"1. run the command"| document["core::Document"]
  session -->|"2. write one line"| keeper["core::Keeper<br/><small>the project's recovery folder</small>"]
  session -->|"save, open"| files["files.cpp<br/><small>manifest, document, upgrades</small>"]
  files --> zip["zip.cpp<br/><small>the archive</small>"]
  files --> disk["disk.cpp<br/><small>replace in one step, locks</small>"]
  keeper --> disk
  timer["Project::tick, once a second"] -->|hc_tick| api
  session -->|"60 s after a change, on a thread"| copy["copy-n.hackcad"]
```

| File | What it does |
|---|---|
| `src/core/session.h` | `Session`: the document, its file, the save state, recovery copies and restoring |
| `src/core/files.h` | From a model to the bytes of a project file and back, with the upgrades of older formats |
| `src/core/zip.h` | Reads and writes zip archives |
| `src/core/recovery.h` | The recovery folder: journal, copies, and what a crash left behind |
| `src/core/disk.h` | Everything that differs between the systems: paths, replacing a file, locks, reasons for an error |
| `src/shell/status_bar.h` | The save state at the bottom of the window (SCR-SHELL-04.E1) |
| `src/shell/restore_dialog.h` | The question after a crash (DLG-SHELL-02) |
| `src/shell/project_files.h` | Saving, opening and closing in the app, with the questions: [Window and projects](window.md) |

## The project file

| Entry | What HackCAD does with it |
|---|---|
| `manifest.json` | Format version, app version, the version of the [rules for names](naming.md#in-the-file) (`naming`), units, the [project type](units-and-types.md) and the built-in type it is based on, the added tool sets (`toolSets`, only when there are any), title, author, licence |
| `document.json` | Parts and features; `geometry` has the shapes of [imported bodies](import.md#in-the-project), each once, by its SHA-256 |
| `library/` | An empty folder in a new file; `library/<ID>.json` holds the copy of a [library part](library.md#the-copy-a-project-keeps) the project uses, as its file was; other entries are kept |
| `cache/` | Dropped. The [cache of shapes](rebuilding.md) is in memory only, so a file that is opened is built anew |
| anything else, also `thumb.png` | Kept as it is in the archive |

- **Equal projects give equal bytes.** JSON has one member per line in alphabetical order, with LF, and the archive has a fixed
  time stamp.
- **Entries are stored, not compressed.** Compressed ones are read, because other programs write them. That takes about 400
  lines, so no zip library was added.
- **What HackCAD does not know stays.** Unknown fields are kept in `Feature::unknown`, `Part::unknown`, `Model::unknown` and the
  manifest, and unknown entries stay packed. A feature of an unknown type is kept but has no shape.
- **Damaged files** give an error, never a crash. `zip_test` changes random bytes in 10,000 archives to check it.
  A damaged [shape in a project](kernel.md#shapes-kept-as-text) makes its step fail, and the rest opens.

Saving writes a new file in the same folder, hands it to the disk and then puts it in the place of the old one. Whatever happens,
the file is the old or the new one, never half of each.

**Paths** have `/` inside the app on every system: `Project::path()` turns round what the core says. Only what people read goes through
`QDir::toNativeSeparators`. Two spellings of one file, such as with other letter case on Windows, are one entry in the list of the last projects.

### To change the format

1. Add a step to `current_format().upgrades` in `files.cpp`. The number of steps is the format version, so this raises it.
2. Put a file of the new version into `tests/core/samples/`, with the volumes it has to give. Never remove an old one.

A change of the [rules for names](naming.md#in-the-file) has a version of its own and needs a step here as well.

| Version | What changed |
|---|---|
| 0 | The first one. `units` is `mm` or `in` |
| 1 | `units` is `mm`, `in_fractions` or `in_decimals`; `projectType` and `basedOn` are new. A project of version 0 in inches becomes woodworking in fractions, one in millimetres becomes 3D print |
| 2 | `naming` in the manifest and the journal is new. The ends of an extrude are [called after their region](naming.md#in-the-file), and references have `seen`, what the part looked like |

Opening runs the missing steps in order. Before such a file is saved for the first time, the original is copied to
`‹name›.v<N>.hackcad`, or `‹name›.v<N>-2.hackcad` when another file has that name.

A file of a newer format gives `HC_NEWER_FILE`. When the member agrees, `hc_open_newer` opens it, and saving keeps its version.

## The recovery folder

It is `recovery` in the app's local data folder. Every open project gets a folder in it at its first change:

| File | Content |
|---|---|
| `lock` | Held while the project is open. The system lets go of it when the program ends, also in a crash, so a lock that is free marks a project that was left behind |
| `journal.jsonl` | First line: which file, with size and checksum, or what the new project was like and was named. Then one line per change. Each line with stored names has `naming` |
| `copy-<n>.hackcad` | The project after the first n changes |
| `spare` | The copy before the newest, kept so that the next copy is written over its space instead of a new file (#218). Restoring never reads it |

A line has a `time` and one of these: `command`; `undo` or `redo`, with the whole document in `to` when the step is older than
the file or the newest copy; `state`, the whole document, after the journal fell behind a copy.

The journal is handed to the system before the caller hears that a command succeeded. That survives a crash of HackCAD. Against
a power cut, the journal is also flushed to the disk before each copy.

A copy is written as any file is (`disk::replace`): under another name, flushed, then renamed over its own name, so a crash
leaves either nothing or a whole copy. From the second copy of a session on, the copy before the newest is not deleted but
renamed to `spare`, and the next copy is written into it: `spare` is renamed to the temporary name first, written over, cut
to its new length, flushed and renamed. The newest copy is not touched until the next one is complete.

**Restoring** starts from the saved file if it is still the same, and replays the whole journal, so every undo step since the
last save comes back. Otherwise it starts from the newest copy and replays the lines after it. If a line cannot be replayed, it
stops there and says how many are left out. If there is neither the file nor a copy, it refuses and keeps the data.

Saving starts a new journal. Closing a project in the normal way deletes its folder; the app [asks first](window.md) when there is unsaved work.

## Measured

On Apple silicon, 14 December 2026, optimised core:

| What | Time |
|---|---|
| A change with its journal line, 500 features | 0.1 ms |
| Restoring 10,000 changes of that project | 0.3 s |

## For tests and debugging

- `Project()` without a recovery folder keeps no recovery data. Only `main.cpp` names the real folder. A test must give a
  temporary one.
- The clock is a parameter, so a test makes a minute pass by changing a number.
- A test that copies the data of an open project leaves out `lock`, which Windows lets nobody read, and makes an empty one.
- `tests/shell/left_behind.h` leaves recovery data behind as a crash does. `tests/core/crash_child.cpp` is a program that is
  really killed.
- `session.killed_at_a_random_moment` runs 50 of them at once. It took between 10 and 140 s on the same computer, with the
  processor mostly idle. Simple pauses in a shell script were stretched as well at that time; the cause is not known.
- `session.autosave_does_not_get_in_the_way` (R-APP-007 TC-2) judges the best of up to 24 runs against 5 ms and prints each: the changes while the copy is
  written, and the 20 after it, each have to hold the limit in one of the runs, which need not be the same one (#368).
  Its runs start after a second copy, so that every copy in them goes over `spare`, as in the app from the third copy on.
  `session.a_copy_goes_over_the_space_of_the_one_before` checks with a hard link that the spare's file is the one written
  over, also with a shorter copy, and that a crash is restored from it.
  Its project holds a 128 MB file, because 2,000 features alone are copied in under 4 ms: with them only, a copy written
  on the thread of the window passed. The test now measures a change that waits for its copy (about 27 ms on Apple
  silicon) and fails if that is under 10 ms. Tried with a copy written on the window's thread, and with a journal that
  leaves out the changes made during a copy: it fails with both. In the simulator the times are [not judged](smoke-builds.md).
  The 5 ms hold for the optimised builds only. With the sanitizers (`HACKCAD_SANITIZE`), without optimisation and in
  WebAssembly (`timing::SLOW_BUILD`, `timing::WEBASSEMBLY` in `tests/core/timing.h`) the longest change is held to half
  of the change that waits for its copy, which still fails a copy written on the window's thread (#217). GitHub's
  sanitizer job had failed now and then with 6 to 13 ms in every one of the 8 runs; a sanitizer build on a Mac shows
  0.2 ms.
- **A pause that was not HackCAD's (#218).** The copy's thread shares no lock with the window, but the journal line of a
  change is written on the window's thread, and it stays there so that no change is lost in a crash (R-APP-008). On a Mac
  the system held that line for 24 to 61 ms in 1 first run in 13 (9 of 120, optimised; 8 of 60 with the sanitizers) when
  the previous 128 MB copy had been deleted about a second before: APFS frees its space then. Writing the copy past the
  system's cache (`F_NOCACHE`, 2 of 60) or in 4 MB pieces each flushed (3 of 60) did not stop it; `F_FULLFSYNC` made it
  happen in every run. Keeping the old copy did: so the copy before the newest becomes `spare` and the next copy goes
  over it. Measured in 60 first runs with every copy over the spare, twice: optimised 0 and 0 over 5 ms (longest 3.3 ms
  more than the median); with the sanitizers 0 and 3 (6.0, 11.6 and 25.7 ms, under their bar of half the 65 ms of a
  change that waits for its copy). The first two copies of a session still make new files; when
  the second one was measured, 1 run in 60 had a change held 40.7 ms. Linux and Windows were not measured; the code is
  the same there (`ftruncate`, `_chsize_s`). In WebAssembly under Node every run had 15 to 38 ms, most likely because
  Node makes the file calls of all threads on one thread; that was not measured again.
- The journal is text: to see what happened before a crash, read it.

## Known limits

- **Numbers** are 64-bit floating point. An unknown whole number above 2^53 loses digits.
- **A project open in two HackCADs** is not noticed; the last one to save wins.
- **"Open last autosave"** (SCR-SHELL-01.S5) is not offered for a damaged file (queued, #348). After a crash the work is restored as before.
- **Not there to test yet:** the shape cache and thumbnails. Library copies are tested with `library::keep` ([Library](library.md)) and `insert_part` ([Inserting library parts](inserting-parts.md)).
