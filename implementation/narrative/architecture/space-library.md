---
title: The space library and approval
---

# The space library and approval

How the library of a space is read from a shared folder, kept for when that folder cannot be reached, and how parts sent to it
wait for the admin's approval, as the code on `main` is built (#58). It implements R-LIB-007 (built-in, space and own libraries
side by side) and R-LIB-008 (approval), on the Library rail SCR-LIB-01 (E8, S4, S5) and the dialog DLG-LIB-04. The work is that of
A-LIB-1; [Library parts and the Library rail](library.md) describes the parts themselves.

## The folders

The space folder is the one chosen in Settings; HackCAD reads and writes it as an ordinary folder of a mounted drive. It opens no
network connection of its own (R-APP-020): the drive does that.

| In the space folder | What it holds | Who writes it |
|---|---|---|
| `library/*.json` | the approved parts, one file each | the admin |
| `library/approval.settings` | `{"askForApproval": true}`, the space's setting | the admin |
| `library-requests/<id>.json`, `<id>.request.json` | a part waiting, with its owner, date, state (`waiting`, `returned`) and the reason of a return | members and the admin |
| `library-earlier/<id>@<version>.json` | each version that a newer one replaced | the admin |

The admin is whoever may write to `library/`: `library::may_approve()` tries to make a file there (R-LIB-008 C2). HackCAD keeps
no accounts; the owner of a request is the name of the computer account. The requests folder can be read by everyone who can read
the drive: HackCAD shows a request only to its owner and the admin, but it does not hide the files.

Every file is written to another name first and then takes its place in one step (`space_files::put_file`), so that another computer
never reads half of one (R-LIB-007 C3). All of them are data: nothing in them is run or followed, and a faulty one is skipped,
written to the log and named on the rail (C7).

## Reading in the background

```mermaid
sequenceDiagram
  participant Rail as LibraryRail (shell)
  participant Job as LatestJob (worker thread)
  participant Core as library::load_library
  participant Drive as space folder
  Rail->>Job: Reading (try_space = false)
  Job->>Core: hc_read_library
  Core-->>Rail: built-in, own parts and the local copy (state "waiting")
  Rail->>Job: Reading (try_space = true)
  Job->>Core: hc_read_library
  Core->>Drive: read_space() on its own thread
  alt answers within 5 s
    Drive-->>Core: files, admin, requests
    Core->>Core: write_copy() to cache/space-library.json
    Core-->>Rail: state "reached"
  else no answer
    Core-->>Rail: parts from the copy, state "offline"
  end
```

`library::load_library()` (`src/core/library/space.cpp`) waits for the folder at most `SPACE_PATIENCE`, 5 s (R-LIB-007 C4). The
reading goes on alone when it is late; its result is dropped. The local copy, `cache/space-library.json` in the member's folder,
holds the files of the space library as last read, with the folder they came from, so that pictures are drawn from it as from the
folder (C5). The rail shows the parts at once from the first reading and replaces them when the second one ends.

On the rail (`src/shell/library_space.cpp`) the chips My library, Space and Built-in filter the cards (E8); Space is off when no
folder is chosen. While the folder is offline a grey line with Retry stands under the chips (S4). The member's own requests are a
line each, waiting or returned with the reason (S5). The admin has a badge after Space with the number of parts waiting.

## Changes

Each change goes through `hc_change_space_library()` with `do`: `send`, `approve`, `return`, `bringBack` or `askForApproval`
(`src/core/hc_space.cpp`), on a worker thread, because the folder may be slow. A refusal comes back as text and is shown on the rail
and in the dialog (DLG-LIB-04 S3); the library is read again after every change.

- **Send**: a request, or straight onto the shelf when the space does not ask for approval (R-LIB-008 C1, C6). A built-in ID, or
  one that another member's waiting request has, is refused. There is no Publish dialog yet (DLG-LIB-01, a later issue).
- **Approve**: only by the admin, and only when every size of the part builds here: `library::fails_to_build()` builds each size
  with the model's commands and names the one that fails (C5). The version on the shelf moves to `library-earlier/` first (C7).
- **Return**: only with a reason that is not empty; the request stays, marked `returned`, for its owner (C3, C4).
- **Bring back**: the admin's "Bring back version n" in a space part's details puts a kept version on the shelf again, keeping the
  one it replaces.

## The review dialog

`LibraryReview` (`src/shell/library_review.cpp`) is DLG-LIB-04 for the admin. `hc_request_library()` makes a library of the
requests' parts, so that their pictures, sizes and settings come from the same code as the rail's. The list (E1) shows the parts
waiting; the preview (E2) draws the chosen size in the background, which also shows whether it builds; the settings are shown, not
changed. What changed (E3) comes from `library::changes()`: version, name, sizes, open settings and values, old and new. The row
of E4 has "Ask for approval", the reason, Return with reason and Approve, which is off when the part does not build (S2).
Suggestions to the owner of a part (E5) are not built.

## Newer versions in a project

A project keeps a copy of every library part it uses, with its version, so a newer version on the shelf changes nothing by
itself (R-LIB-007 C6). `LibraryInsert` compares the versions after every reading; the part's row in the model tree then says so in
its tip, and its menu offers "Update to version n", which replaces the kept copy with the `update_part` command in one step of
undo.

## Tests

`tests/core/library/space_test.cpp` covers the three origins, a folder that hangs, writing while another reader reads, approval,
return, a part that does not build, earlier versions and the space without approval (R-LIB-007 TC-1 to TC-3, R-LIB-008 TC-1 to
TC-3). `tests/shell/library_space_test.cpp` takes the folder away while HackCAD runs, switches the chips and goes through a review
in the dialog; `tests/shell/library_insert_test.cpp` updates a part to a newer version and undoes it. The test of folder permissions is skipped
on Windows and when run as root, where a read-only folder can still be written.
