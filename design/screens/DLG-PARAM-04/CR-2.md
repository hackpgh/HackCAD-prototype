---
id: DLG-PARAM-04.CR-2
target: DLG-PARAM-04
kind: correction
version: pending
date: 2026-12-23
issue: "#54"
summary: "as built (#54): opened from File > Batch export, the search or the Variants link; the progress says which of how many and waits for a rebuild; a stop names the files kept; part names keep their capitals"
pins: [definition@0.11.2]
from: 5b142183f298
to: 2890f0d4db16
---

## Clauses

@ E4 edit
~ Include rows | one tick per other part, such as "Include baseplate", each with its own name field | off by [-default-]{+default; the part's name is shown as the project writes it+}
@ S4 edit
~ state working: → a progress bar with the variant's [-name,-]{+name+} and [-Cancel-]{+"2 of 5", and Cancel; while the model is still being rebuilt, "Waiting for the model to be rebuilt…"+}
@ I1 replace
- entry: Export ▸ Batch, or the link in SCR-PARAM-03
+ entry: File ▸ Batch export…, the search ("Batch export", also found as Variants, Design table or Sizes), or the Export ▸ Batch link in SCR-PARAM-03
@ I2 edit
~ Cancel while working keeps the files already written and says which they {+are: "Stopped; these files +}are{+ kept: …"; no file is left half-written+}

## Files

(none)
