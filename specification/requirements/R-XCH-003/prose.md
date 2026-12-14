**Requirement.** Ctrl/Cmd+E opens the export sheet from any workspace. It covers the selected bodies, or every visible body if none is selected. Only formats that fit the selection are offered. Reference parts are never included. A preview shows the facets, the number of triangles and the file size, and follows a change of quality within a second. Files are named after the project and the body, such as `pocket-arcade-Front.stl`, and saved beside the project unless another folder is chosen. If two bodies have the same name, `-2` is added. A body too large for the chosen printer is reported with both sizes and a link to split it, but can still be exported. Existing files are replaced only after a question. Export runs in the background and can be cancelled, and no half-written file is left.

**Rationale.** One predictable way out of the app for every workspace (SRC-16#p18).

**Verification.** Qt Test on the sheet.
