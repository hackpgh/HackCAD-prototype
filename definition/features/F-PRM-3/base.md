---
id: F-PRM-3
title: Design tables, variants and configurator
status: active
version: 0.2.0
rev: 0
page: FEAT.PRM
slot: features
order: 3
source: [SRC-15#p17, SRC-15#p21, SRC-15#p29, SRC-18#p31, SRC-18#p40, SRC-25#p13, SRC-25#p14, SRC-25#p15]
requires: [F-PRM-1, F-FEAT-2]
hash: 3e7edc1716cf
---

G1: One model serves many sizes, without a file per size.
C1: Should: hold a table of named variants, each with its own values for the chosen parameters and a quantity (PM-4, MX-8).
C2: Should: show a picture of each variant, and bring the model to a variant's sizes when it is chosen (UF-69).
C3: Should: show all variants together and point out any that cannot be built.
C4: Should: export every variant in one step as 3MF or STL, with file names built from parameter values (MX-8).
C5: Could: insert parameter names into the file name without typing them (UF-71).
AC1: A table with Screws 1×1×3, Bits 2×1×3, Drivers 3×1×6 and Tools 3×2×6 has four rows with pictures, and choosing Tools makes the model 3 × 2 × 6 units (UC-1). (SRC-25#p13, step 12)
AC2: Showing all variants presents the four bins side by side, and one that cannot be built is marked with its reason (UC-1). (SRC-25#p14, step 13)
AC3: Batch export with the name bin-{units_x}x{units_y}x{units_h} and the baseplate included writes bin-1x1x3.3mf, bin-2x1x3.3mf, bin-3x1x6.3mf, bin-3x2x6.3mf and baseplate-3x2.3mf (UC-2). (SRC-25#p15, step 14)
AC4: Exporting variants leaves the open model at the sizes it had (UC-2).
N1: The 3MF writer is F-XCH-2, built in the same stage (S5). Packing variants onto print plates belongs to F-PRT-3.
<!-- file: prose.md -->
**Problem.** A storage bin is needed in four sizes. Copying the model four times means fixing every later mistake four times.

**Change.** A variant is a named set of parameter values with a quantity. The table shows a picture for each, and choosing a row takes the model to those sizes. All variants can be shown together, which reveals a size that does not work before anything is printed.

Every variant can be exported in one step. File names are built from the values, such as bin-2x1x3.3mf, so each file says what it is.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Make a family of sizes from one model
---

**Actor.** A member with a parametric part.

**Precondition.** The part's main sizes are parameters.

**Goal.** Define the sizes that are needed and see that each one works.

**Outcome.** The project holds a named set of variants, each seen and checked.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Export the whole family
---

**Actor.** A member ready to print.

**Precondition.** The project has variants.

**Goal.** Get one correctly named file per variant.

**Outcome.** The files are written with names that state their sizes, and the model is unchanged.
