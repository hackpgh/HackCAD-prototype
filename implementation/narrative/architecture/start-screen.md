---
title: Recent projects, templates and samples
---

# Recent projects, templates and samples

How the start screen lists the last projects, starts a project from a template or a sample, and how a project is published as a
sample, as the code on `main` is built (#60). It implements R-APP-015 (recent projects and starter templates) and R-LIB-011
(sample projects), on the start screen SCR-SHELL-01 (E6, E8, E9, S4, S7, I4), the sample gallery SCR-LIB-03 and the dialog
DLG-LIB-02. [Window and projects](window.md) describes the start screen as a whole; [The space library and
approval](space-library.md) the shared folder that samples are kept in beside the library.

```mermaid
flowchart LR
  screen["StartScreen<br/><small>SCR-SHELL-01</small>"] --> looks["RecentLooks<br/><small>start_recent.h</small>"]
  screen --> gallery["SampleGallery<br/><small>SCR-LIB-03</small>"]
  looks -- "beside the window" --> disk[("project files,<br/>thumbnails")]
  gallery -- "hc_read_samples, beside the window" --> shelf[("built-in, space,<br/>member's samples")]
  window["StartWindow"] --> files["ProjectFiles"]
  files -- "hc_new_from_starter, hc_new_from_sample" --> core["core"]
  window --> publish["SamplePublishDialog<br/><small>DLG-LIB-02</small>"]
  publish -- "hc_publish_sample" --> shelf
```

| File | What it does |
|---|---|
| `src/core/starters.h` | `core::starters()`: the templates and the built-in samples in `data/starters/*.json`, each a part, its sizes as settings and a short list of commands. A template has no type; a sample has a type, a description, an owner and the name of a drawn picture. An `insert_part` step names a built-in library part in `library`, and `build_starter` puts in the file that part has now |
| `src/core/library/samples.h` | `offer_of`, `publish_sample`, `read_samples`, `approve_sample`, `return_sample`: samples as folders of `sample.json`, `sample.hackcad` and `picture.png` |
| `src/core/hc_samples.cpp` | The C API of samples: `hc_sample_offer`, `hc_publish_sample`, `hc_read_samples`, `hc_change_samples`, declared in `include/hackcad/hc_library.h`; `hc_new_from_starter` and `hc_new_from_sample` are in `hc_api.cpp` with the other ways to open a project |
| `src/shell/start_recent.h` | `RecentLooks`: whether each recent file is there and its thumbnail, looked at beside the window; `missingRow()`, the row of a file not found; `keepThumbnail()` |
| `src/shell/start_screen.h` | The start screen: the recent rows, the template cards, the gallery, and a `.hackcad` file dropped on it |
| `src/shell/sample_gallery.h` | `SampleGallery`: cards, the type filter, the details with "Start from this", and for the space's admin Return and Approve |
| `src/shell/sample_publish_dialog.h` | `SamplePublishDialog`: Project ▸ Publish as sample project… |
| `src/shell/settings.h` | The recent list (`addRecent`, `removeRecent`, `replaceRecent`), kept per member, and `thumbnailFolder()` beside the settings file |

## Recent projects

The settings keep the last ten projects with the time each was opened, newest first, in the member's own settings file (R-APP-015
C1, C3). The path kept is the file's own (`canonicalFilePath()`, or the cleaned path when the file is not there), so a file reached by another path, such as a link or a detour
through `..`, is listed once.

The start screen shows a row for each at once, from the list alone, and asks `RecentLooks` whether the files are there: that runs in
a `LatestJob` per row beside the window, so a removable or network drive that does not answer holds up its own row only, which
keeps an empty picture until it answers (C2). A file that is not there gets the row of S4: grey, a warning triangle, "File not
found", **Locate…**, which opens the file chosen and puts its path in place of the old one, and **Remove from list**.

Each time a project is saved, the window keeps a picture of the view, made smaller, in `thumbnails/` beside the settings file,
named by a hash of the file's own path (`canonicalFilePath()`); the row shows it. A project without a kept picture shows a drawn box.

**File ▸ Open recent** lists the same projects with thumbnail, name, folder and date (or "File not found"), and the numbers 1 to 9
as accelerators; it is disabled while the list is empty. Its entries change in place when a look comes in, as the menu may be open.
A `.hackcad` file dropped on the start screen opens as Open… does (C6, I4).

## Templates

A template card creates a project of the chosen type, with the name and the units shown above, built from the template's
commands by `hc_new_from_starter` (C4, C5). The project has no file and no undo; the template is data in the program and is never
written. Box, Enclosure and Bracket are there for every type; a type adds the templates its profile names (`Bookshelf` for
woodworking, `Storage bin` for 3D print). The cards are enabled when Create is.

## Samples

`hc_read_samples` reads three shelves: the built-in samples (`data/starters/sample-*.json`), the space's `samples/` and the
member's own (`samples/` in their member folder). The space folder is read on a thread of its own for at most five seconds; past
that, or when it is not there, the state is `offline` and the gallery shows the built-in and the member's samples with "Space
samples are offline" (R-LIB-011 C6). The gallery reads when the start screen shows and when the space or member folder changes, in
a `LatestJob`, so the start screen never waits for it.

A card shows the picture, the title, the owner (or "Waiting for approval", "Returned") and the type (C4); the filter shows all or
one type. A card is known by its origin, state and ID together, because a new version of a sample waits under the same ID as the
one that shows. A click shows the details:
picture, title, description, owner, what it includes and **Start from this**. A space sample opens with `hc_new_from_sample` as a
new project without a file, named after the sample, so that saving asks where and the sample is never written (C5); a built-in one
is built from its starter as a template is. Five samples are built in; the largest, Handheld, has 316 commands and takes about half a second, in which the window waits
([A case around a board](enclosures.md#the-handheld-sample)).

Publishing (DLG-LIB-02, Project ▸ Publish as sample project…) needs a saved project: with changes not saved, the dialog offers
Save and continue first. It offers the space's gallery when the last reading reached it, and My samples. `hc_sample_offer` says
what the project has besides its parts: print plates, a pin map, and linked files, whose shapes are in the project already and go
along as a copy (S2). `publish_sample` writes a full copy of the model without undo and without paths, leaving out what is not
ticked (C1, C2), with the picture of the view at that moment. In the space it is in the gallery at once, or, when
the space asks for approval, it waits for the admin in `sample-requests/<id>/` as parts do (R-LIB-008, C3); the admin sees waiting
samples in the gallery with Return and Approve. A title another member's sample has is refused, and the dialog says so.

The dialog writes in a `LatestJob` beside the window, since a space folder may be on a slow drive (A-UI-1 K2): the job opens the
saved file in a context of its own (`Project::publishSample`) and never touches the open project. Meanwhile the button says
"Publishing…" and the dialog can be closed; a refusal after that comes as a message.

## Tests

| Test | What it checks |
|---|---|
| `starters_test` | Every template and built-in sample builds in millimetres and in inches, with sizes that follow the units; the types name templates that exist |
| `samples_test` | Publishing copies the project without undo, paths or what is not ticked; requests wait; approval, return, other members' titles; a space that is not there, or does not answer (macOS and Linux), is offline after the patience; a damaged sample is skipped |
| `recent_projects_test` | Ten newest first, once per file however reached, per member; missing files with Locate… and Remove from list; a drive that does not answer leaves the start screen usable; thumbnails; File ▸ Open recent; templates; a dropped file opens |
| `sample_gallery_test` | Cards with owner and type, and the filter; a new version that waits beside the one that shows; offline; Start from this for a space sample, whose file stays the same after the copy is saved, and a built-in one; Handheld saved under a name of its own, while the sample stays as it was; Publish beside the window, with save first and with a title that is refused |
| `screens_test` | SCR-SHELL-01, SCR-LIB-03 (and offline) and DLG-LIB-02 (and save first) against their clauses |

## Known limits

- **Built-in samples are built in the window's thread**, not beside it: half a second for Handheld on a fast computer, longer on a slow one.
- **No moving pictures:** the [motion studies](motion-studies.md) of a project go along with its sample, without a choice in DLG-LIB-02. Its picture is the
  view as it is (no "Moving"), and gallery cards stand still (SCR-LIB-03 E1, I2).
- **No size in the details** (SCR-LIB-03 E3): a sample's size is not stored with it yet.
- **No test yet** that a member's own samples show while the space cannot be reached (R-LIB-011 C6, #360); the code does it.
- **"No samples yet"** (SCR-LIB-03 S1) is built but does not show while HackCAD has samples of its own.
- **Closing the app** waits for a look at a drive that does not answer, or for a sample being written, to end.
- **"Open last autosave"** is not offered for a project that cannot be opened (SCR-SHELL-01 S5).
