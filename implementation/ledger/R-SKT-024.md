---
requirement: R-SKT-024
title: Three ways out of a clash
status: partial
version: 0.12.6
date: 2026-12-18
issue: 220
---

# R-SKT-024 — Three ways out of a clash

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.12.6 | 2026-12-18 | partial | #220 | A clash that names its rules and finds no way out tries each rule alone again with the patient solver, so clash 3/24 now offers two ways (its 22.4 mm side, then its 30 mm side), each held; wishes::NO_WAY is empty, all 440 wishes give 1,543 ways and no other clash changed. Not met: the reference of C1 for the distance of an offset, as nothing measures it | [Rules of a sketch](../narrative/architecture/sketch-rules.md) |
| 0.10.27 | 2026-12-17 | partial | #191 | Every way out is tested: clash_wishes.every_way_out_holds chooses each way of the first four wishes of each sketch (139 ways) and all_440 all 1,541; each holds every rule. Not met: clash 3/24, which names its 2 rules, offers no way out against C8, listed in wishes::NO_WAY; and, as before, the reference of C1 for the distance of an offset, as nothing measures it | [Rules of a sketch](../narrative/architecture/sketch-rules.md) |
| 0.10.8 | 2026-12-16 | partial | #177 | Ways out are found by halving the lines that hold beside the new rule, newest last, with the old search where that finds nothing new: 1541 ways for 261 clashes instead of 1366, and no clash offers fewer. A refusal of the command line and the view sketch_rule say only why. Not met: the reference of C1 for the distance of an offset, as nothing measures it | [Rules of a sketch](../narrative/architecture/sketch-rules.md) |
| 0.10.8 | 2026-12-16 | partial | #24 | The three ways out are now reached by typing a new or a changed size on its label. Not met: the reference of C1 for the distance of an offset, as nothing measures it | [Rules of a sketch](../narrative/architecture/sketch-rules.md), [Sketch solver](../narrative/architecture/sketch-solver.md), [Dimensions of a sketch](../narrative/architecture/dimensions.md) |
| 0.10.8 | 2026-12-16 | partial | #19 | The card offers Keep new, Keep old and, for a dimension, a reference that only measures; another rule to remove is behind a button of its own. Each choice says what goes, is shown in the view while it is pointed at, and is one undo. A changed size has the same choices through change_rule; no tool changes one yet (issue 24). Not met: the reference of C1 for the distance of an offset, as nothing measures it | [Rules of a sketch](../narrative/architecture/sketch-rules.md), [Sketch solver](../narrative/architecture/sketch-solver.md) |
| 0.10.8 | 2026-12-16 | implemented | #19 | The card offers Keep new, Keep old and, for a dimension, a reference that only measures; another rule to remove is behind a button of its own. Each choice says what goes, is shown in the view while it is pointed at, and is one undo. A changed size has the same choices through change_rule; no tool changes one yet (issue 24). An offset has no reference, as nothing measures it | [Rules of a sketch](../narrative/architecture/sketch-rules.md), [Sketch solver](../narrative/architecture/sketch-solver.md) |
