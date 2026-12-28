Evaluates named values and formulas. A formula can use other parameters and mix units, such as `travel + 100` or `3 in + 5 mm`; parameters are evaluated in dependency order and a cycle is refused with the loop named (SRC-15#p39, SRC-15#p46).

Names are looked up in scopes. A name used in a part is found in that part first, then in the project. `printer.slip`, `stock.thickness` and `gear.teeth` name the printer, material and template scopes, which are read-only here and come from a profile, the stock a part was cut from, or a library part (SRC-15#p39, SRC-18#p5). Variant tables are sets of parameter values, so a variant is only another way to fill in the same parameters.

The engine is a pure function from a parameter table to values, with no knowledge of features. The document store asks it to check an expression before a command is accepted; the evaluator asks it for values.

**Tolerances and fits.** `src/core/tolerance` works out what a tolerance allows and looks up fits in `data/fits/iso-286.json` (#85). The table is read-only data that names its source; codes and sizes outside it are refused, never estimated.
