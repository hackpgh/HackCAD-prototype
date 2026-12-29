---
title: The space library and approval
---

# The space library and approval

How the library of a space is read from a shared folder, kept for when that folder cannot be reached, and how parts sent to it
go to the shelf at once or, in a space that asks for approval, wait for the admin, as the code on `main` is built (#58, #59, #341). It implements R-LIB-007 (built-in, space and own libraries
side by side), R-LIB-008 (approval), R-LIB-009 (publishing a part as a template) and R-LIB-010 (suggestions to a part's owner), on
the Library rail SCR-LIB-01 (E6, E8, S4, S5), the Publish dialog DLG-LIB-01, the review dialog DLG-LIB-04 and the switch in Settings,
DLG-SHELL-03 E8. The work is that of
A-LIB-1, and what is kept beside the parts (the approval setting, requests, replaced versions, suggestions and samples) is
M-LIB-2; all are plain files, and there is no server. [Library parts and the Library rail](library.md) describes the parts themselves.

## The folders

The space folder is the one chosen in Settings; HackCAD reads and writes it as an ordinary folder of a mounted drive. It opens no
network connection of its own (R-APP-020): the drive does that.

| In the space folder | What it holds | Who writes it |
|---|---|---|
| `library/*.json` | the approved parts, one file each | the admin |
| `library/approval.settings` | `{"askForApproval": true}`, the space's setting; without the file approval is off (R-LIB-008 C6) | the admin |
| `library-requests/<id>.json`, `<id>.request.json` | a part waiting, with its owner, date, state (`waiting`, `returned`) and the reason of a return | members and the admin |
| `library-earlier/<id>@<version>.json` | each version that a newer one replaced | the admin |
| `library-suggestions/<id>/<n>.suggestion.json`, `<n>.part.json` | a suggestion to a part's owner (author, date, text, state `open`, `taken` or `closed`, reply) and its changed copy, at most 20 MB | any member; the owner answers |
| `bits/<id>.json` | a bit of the space, with shop name and drawer ([Tool library and speeds](tool-library.md)) | whoever may write there |
| `samples/<id>/` | a sample project: `sample.json`, `sample.hackcad`, `picture.png` ([Samples](start-screen.md#samples)); a member's own are in `samples/` of the member's folder | members, or the admin on approval |
| `sample-requests/<id>/` | a sample that waits for approval or was returned | members and the admin |

The admin is whoever may write to `library/`: `library::may_approve()` tries to make a file there (R-LIB-008 C2). On an open
network share that is every member, which is why approval is off until somebody turns it on (SRC-45). HackCAD keeps no accounts; the owner of a request is the name of the computer account. The requests folder can be read by everyone who can read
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
line each, waiting or returned with the reason (S5). A badge after Space counts
the parts waiting for the admin and the open suggestions on the member's own parts; it is there only while there is something to
count, whether approval is on or off, and opens the review dialog.

## Changes

Each change goes through `hc_change_space_library()` with `do`: `save`, `send`, `publish`, `approve`, `return`, `bringBack`,
`askForApproval`, `suggest`, `takeOver` or `closeSuggestion`
(`src/core/hc_space.cpp`, declared in `include/hackcad/hc_library.h`), on a worker thread, because the folder may be slow. A refusal comes back as text and is shown on the rail
and in the dialog (DLG-LIB-04 S3); the library is read again after every change.

- **Send**: straight onto the shelf, or a request when the space asks for approval (R-LIB-008 C1, C6). A built-in ID, or
  one that another member's waiting request has, is refused.
- **Publish** (R-LIB-009): `library::template_of()` (`src/core/library/publish.cpp`) makes the file of a template from a part of
  the open project: its steps and only the parameters they depend on (C2), each setting open or locked with its label and limits
  (C1, C3), and the named sizes. `library::publish()` builds every size first and refuses when one fails (C4), refuses a name or
  ID that another owner has on the shelf or waiting (C6), and counts the owner's versions from 1 (C5). It goes to the space (onto
  the shelf, or as a request when the space asks for approval) or to the member's own library when the space cannot be written (C7); the project is
  not touched.
- **Suggest, Take over, Close** (R-LIB-010 C2, C3): `src/core/library/space_suggestions.cpp`. A suggestion is stored beside the
  part, never in it; a changed copy must be a library part of the same ID and at most 20 MB. Only the part's owner takes one over
  (the copy is written as a project with `library::write_project()` in the member's suggestions folder and opened) or closes one,
  with a reply that is not empty.
- **Approve**: only by the admin, and only when every size of the part builds here: `library::fails_to_build()` builds each size
  with the model's commands and names the one that fails (C5). The version on the shelf moves to `library-earlier/` first (C7).
- **Return**: only with a reason that is not empty; the request stays, marked `returned`, for its owner (C3, C4).
- **Bring back**: the admin's "Bring back version n" in a space part's details puts a kept version on the shelf again, keeping the
  one it replaces.

Before anything is written, the text is read by `space_files::sendable_part()` (`space_files.h`, #357), which `save_part()`,
`send_part()` and `publish()` share. It reads the text as a part ("The file is not a library part: ..." when it is none) and then
refuses a built-in ID and an ID that makes no safe file name (`space_files::not_sendable()`). Each caller's own refusals come after
these. `publish()` reads the stamped file once more with the first half alone, `part_of_file()`.

## The review dialog

`LibraryReview` (`src/shell/library_review.cpp`) is DLG-LIB-04 for the admin. `hc_request_library()` makes a library of the
requests' parts, so that their pictures, sizes and settings come from the same code as the rail's. The list (E1) shows the parts
waiting; the preview (E2) draws the chosen size in the background, which also shows whether it builds; the settings are shown, not
changed. What changed (E3) comes from `library::changes()`: version, name, sizes, open settings and values, old and new. The row
of E4 has the reason, Return with reason and Approve, which is off when the part does not build (S2). Requests that wait when
approval is switched off stay in the list and can still be approved or returned (R-LIB-008 C9).
Below the requests, `LibrarySuggestions` (`src/shell/library_suggestions.cpp`) lists the open suggestions to the member's own
parts (E5): the text, Take over (off without a copy) and Close with a reply. A member who is not the admin sees only this part, and
the badge on the Space chip counts requests and suggestions together.

## The switch in Settings

"Ask for approval" is a checkbox on the page Files of Settings, under Space folder (DLG-SHELL-03 E8, R-LIB-008 C8). It shows the
setting of the space, not of the member. `SpaceApproval` (`src/shell/space_approval.cpp`) stands between the dialog and the folder,
so that Settings never waits for a network drive (A-UI-1 K2):

- It belongs to `ProjectTypes`, which also knows the space folder, and so outlives the dialog: a choice made just before Settings
  is closed is still written.
- It reads and writes on a thread of its own, one at a time for each folder. Several quick clicks end in the last choice. An
  answer for a folder that is no longer the chosen one is dropped.
- After 5 s without an answer the box says that the folder can't be reached; an answer that comes later is still used.
- Quitting HackCAD waits only for a write that has begun, not for a reading.

| State | The box | Its tip |
|---|---|---|
| no space folder | disabled | "Choose a space folder first" |
| the folder is being asked | disabled | "The space folder has not answered yet" |
| no answer, or not there | disabled | "The space folder can't be reached" |
| the member may not write to `library/` | disabled, shown as set | "Only an admin of the space library can change this" |
| the member may write | can be changed | none |

A change that is refused is taken back, with the reason in a line under the box. After a change the rail reads the library again.
Command search finds the setting; while the box is disabled the Space folder field has the focus, and the box gets it once it can be
used.

## The Publish dialog

`PublishDialog` (`src/shell/publish_dialog.cpp`) is DLG-LIB-01. It opens from Project ▸ Publish as template…, from "Publish a part
to this shelf" on an empty shelf, and from Make template… in the Parameters panel's menu. It lists the project's parts and the
shelves (E1), My library or Space library (E2; Space is off without a folder and while it cannot be written, S4), the part's
parameters with a tick, a label and limits (E3), named sizes with Add and Remove, each built in the background and marked "Does
not build" when it fails (E4, S2), and the source of the dimensions as plain text (E7; R-LIB-001 C3 allows no link). Publish is
off with the reason beside it while anything is missing; afterwards the result line says where the part went and Cancel becomes
Close. Not built yet: the picture (E5), the test print (E6) and the tolerance (E8).

## Suggest change

The details of a shared part on the rail (SCR-LIB-01 E6) say "Shared by <owner>" and have a Suggest change box: a text and,
optionally, a part of the open project as the changed copy, made as a template of the shared part's name so that its ID is the
part's (R-LIB-010 C1, C2). A member's own part takes no suggestion.

## Untrusted templates

A published template, and a suggestion, is data written by another member. A template is read with the same checks as every
library part; its settings may hold only a label and limits as text, so a script, a link or an unknown entry is refused (R-APP-019
C3, R-LIB-001 C3). A suggestion to a part that is not there, with an ID that is a path, an empty or too long text, or a copy that
is no part, of another ID or over 20 MB, is refused and nothing is written; a broken suggestion file on the drive is listed as far
as it can be read and never followed. `tests/core/library/publish_test.cpp` tries these broken, huge and hostile files.

## Newer versions in a project

A project keeps a copy of every library part it uses, with its version, so a newer version on the shelf changes nothing by
itself (R-LIB-007 C6). `LibraryInsert` compares the versions after every reading; the part's row in the model tree then says so in
its tip, and its menu offers "Update to version n", which replaces the kept copy with the `update_part` command in one step of
undo.

## Tests

`tests/core/library/publish_test.cpp` covers R-LIB-009 TC-1 to TC-3 and R-LIB-010 TC-1 and TC-2 in the core, with a part that
has no parameters; `tests/core/params_sets_test.cpp` adds the Gridfinity set; `tests/shell/publish_dialog_test.cpp` goes through
the dialog and a suggestion that reaches the owner. `tests/core/library/space_test.cpp` covers the three origins, a folder that hangs, writing while another reader reads, approval,
return, a part that does not build, earlier versions, a space without a stored setting and one that switches approval on and off
(R-LIB-007 TC-1 to TC-3, R-LIB-008 TC-1 to TC-3). `tests/shell/library_space_test.cpp` takes the folder away while HackCAD runs, switches the chips and goes through a review
in the dialog; it also switches approval in Settings as an admin, as a member who may not and with a folder that does not answer, and
checks the badge (R-LIB-008 TC-4); `tests/shell/library_insert_test.cpp` updates a part to a newer version and undoes it. The test of folder permissions is skipped
on Windows and when run as root, where a read-only folder can still be written.
