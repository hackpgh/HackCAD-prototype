**Requirement.** Every printer has five gaps, usable by name in any number field:

| Name | Preset | Value | For |
|---|---|---|---|
| `printer.press` | Tight | 0.05 mm smaller on the diameter | press fits, such as a bearing |
| `printer.slip` | Normal | 0.2 mm per side | sliding fits |
| `printer.run` | — | 0.22 mm per side | running fits, such as a shaft that turns (R-FEAT-023) |
| `printer.hinge` | Loose | 0.4 mm per side | hinges and springs printed in place |
| `printer.clear` | — | 0.25 mm per side | parts that drop in, such as a bin in its baseplate |

`printer.nozzle` is also available. They are read-only inside a project; when the printer or its gaps change, everything that uses them follows. Without a printer, the field says "No printer is chosen" and keeps its last value. Gaps are changed in the printer profile, between 0 and 2 mm; changing a shipped or shared profile makes the member's own copy, which then replaces it in the member's list; only the gaps that changed are marked edited, with the date. Each value remembers whether it is the default, was edited, or came from a test fit.

**Rationale.** The values come from the tutorials: 0.2 (SRC-19#p15, SRC-27#p7), 0.25 (SRC-25#p7), 0.4 print-in-place (SRC-24#p9), and a 22 mm bearing in a 21.95 mm bore (SRC-27#p15). The sources name `printer.slip`, `printer.press`, `printer.clear` and `printer.nozzle`; the name `printer.hinge`, the `printer.run` value and the 0–2 mm range are assumed. The bearing value is a difference in diameter; the others are per side.

**Verification.** GoogleTest evaluates expressions against two profiles; Qt Test edits a value in the dialog.
