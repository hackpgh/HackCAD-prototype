Reads and writes `.hackcad` files and the recovery journal. A `.hackcad` file is a zip with versioned JSON: `manifest.json` (format version, app version, units, thumbnail), `document.json` (parameters, parts, features, sketches, assemblies, drawings), `library/` (copies of the library templates used, so the project opens offline), an optional `cache/` of shapes, and `thumb.png` (SRC-15#p48).

The JSON is written with a stable key order and one feature per array entry, so designs diff well in git. Fields this version does not know are kept and written back, so a newer file survives an older app. Every format change ships one pure function, `migrate_vN_to_vN+1`, and opening an old file runs the chain (SRC-15#p48).

The journal is a separate file that receives each committed command as it happens. After a crash the app reopens the last saved or autosaved project and replays the journal; autosave runs every 60 seconds (SRC-15#p57). The same JSON reader serves profiles and library templates.

The sources name no JSON or zip library. Assumed: a small JSON reader and writer in the core, since stable order and unknown fields need one anyway, and zlib (already pulled in by lib3mf) for the zip.

**As built** (#28). The format of this HackCAD is version 2: version 1 added the project type and told inch fractions from decimal inches; version 2 adds `naming`, the version of the rules by which parts are named, to the manifest, and a `seen` fingerprint beside each stored reference. A change of the rules for names needs a step of its own in `src/core/naming/scheme.*` and one in the format. A file of a newer HackCAD opens only after the member agrees, and keeps what it has that is new.
