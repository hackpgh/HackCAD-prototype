# HackCAD Definition — agent primer

Read this first. Then load only what the task needs; never read `docs/` for facts (it is generated).

**What it defines.** What HackCAD is for, who it serves and what it must let them do: a free desktop CAD/CAM app
for makerspace members, mostly beginners, in four crafts (woodworking, 3D printing, electronics, machining). It is the
input to the design and the specification. It never names screens, controls or code.
Version: `definition/VERSION` (0.x until the definition is stable at 1.0.0).

**Where things are**

| Path | Holds | Normative? |
|---|---|---|
| `definition/features/F-<AREA>-<n>/requirement.md` | the feature as clauses: `G` problem or goal · `C` capability · `AC` acceptance criterion · `N` note | yes |
| `…/prose.md` | the feature written for readers | no — explains |
| `…/usecases/UC-<n>.md` | the feature's use cases, cited `F-<AREA>-<n>.UC-<n>` | yes |
| `…/base.md`, `…/CR-<n>.md` | first released state, then each change | history |
| `definition/areas.md` | area codes used in IDs | yes |
| `definition/narrative/` | reader pages; `<!-- slot: x -->` marks where items are inserted | no |
| `definition/sources/SRC-<n>.md`, `assets/` | the documents the definition came from, unedited | evidence |
| `definition/sources/ING-2.plan.md` | the confirmed stage plan: features, stages S0 to S16, drafts, decisions (section 0) | plan |
| `definition/primer/glossary.md` | every term in one line | reference |
| `definition/primer/map.md` | one line per item (generated) | index |

**IDs.** `F-<AREA>-<n>` is a feature; `UC-<n>` is a use case local to its feature. The design has its own use cases,
`UC-<AREA>-<nn>`. The UC-01 to UC-19 of the old design document (SRC-15) are neither: they appear only in citations.
S1 to S9 after the word "tutorial" or "scenario" are tutorials; "stage S1" is a build stage.

**When sources disagree**, in this order: plan section 0 (the developer's answers), later usability fixes (UF-nn),
the original text. Out of scope for 1.0: equation curves (SK-5), bend (FT-6), adaptive, rest and rotary machining
(CM-9 to CM-11), sketch library (UF-91), electrical checks (UF-97), iPad and web apps.

**Reading and changing.** `vio-docs show <ID> [--prose] [--history]`, `vio-docs locate "<words>"`,
`vio-docs changes <from> <to>`; a released item is changed with `vio-docs draft` and `record`, never in place. Then
`vio-docs build` and `check`. Writing rules: `definition/primer/conventions.md`.
