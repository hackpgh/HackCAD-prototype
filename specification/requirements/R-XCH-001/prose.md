**Requirement.** STL files are produced by a function with no side effects: the same shapes and options always give the same bytes. Files are binary unless ASCII is asked for. Quality is one of three settings:

| Quality | Largest deviation | Largest angle |
|---|---|---|
| Draft | 0.25 mm | 30° |
| Normal (default) | 0.1 mm | 15° |
| Fine | 0.02 mm | 5° |

Each body gets its own file, or all bodies are merged into one. Positions are those in the project. The numbers are in millimetres or, if chosen, inches. All triangles face outward. The number of triangles and the file size are known before anything is written.

The sources name the presets but not their values; the values above are assumed.

**Rationale.** STL carries no units and no repair information, so size and quality must be right when it is written.

**Verification.** GoogleTest with exact expectations, and an independent mesh checker in CI.
