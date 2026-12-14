**Requirement.** A project is one zip file ending in `.hackcad`. It contains `manifest.json` (format version, app version, units, thumbnail reference), `document.json` (parameters, parts, features, sketches, assemblies, drawings), a `library/` folder with a copy of every library template used, and optionally a thumbnail and a shape cache. The project opens from these alone, so neither the library nor a network is needed. The cache is only a shortcut: if it is missing, damaged or old, shapes are rebuilt. A file that is not a zip, or lacks a readable manifest or document, is refused with a message naming the file and the missing part, and is left untouched. Files are shared between members, so entries that try to write outside the archive are rejected, and reading stops at 1 GB of unpacked JSON (limit assumed).

Entries are stored without compression: autosave is quicker, and no library for zip files is needed. Other programs compress when they pack a project again, so reading deflate is built in.

This HackCAD makes no thumbnail and no shape cache, and has no library parts, parameters or drawings yet. It keeps what it finds in `library/`, drops a cache when it saves, and leaves out of `document.json` what a project cannot have yet.

**Rationale.** The file stores intent; shapes are a disposable cache (SRC-15#p46). Library copies keep old projects stable when the library changes.

**Verification.** GoogleTest round trips and damaged files.
