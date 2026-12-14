**Requirement.** Export ▸ Batch writes one file per variant, as 3MF or STL. The file name is a pattern in which {units_x} stands for that variant's value, so bin-{units_x}x{units_y}x{units_h} gives bin-2x1x3.3mf. Buttons above the field insert the names. {variant} stands for the variant's name.

Values in names have no unit and at most two decimals. Characters that a file name cannot hold (/ \ : * ? " < > |) become a dash. The finished names are listed while the pattern is typed. An unknown parameter, an empty name, or two variants with the same name stop the export, with the reason.

Other parts of the project, such as the baseplate, can be ticked to go along once, each with its own pattern. A variant that cannot be built is left out and reported while the rest are written. Files that exist are replaced only after a question. The project itself does not change. {variant}, the rounding and the treatment of special characters are assumed.

**Rationale.** MX-8 and UF-71. "Names built from parameters tell you what each file is without opening it" (SRC-25 step 14). Two equal names must stop the export because one size would silently overwrite the other.

**Verification.** The five files of SRC-25 step 14 are written, and their names and contents are checked.

- TC-1 (Qt Test): SRC-25, step 14.
- TC-2 (GoogleTest): Values in names.
- TC-3 (Qt Test): Names that cannot work.
- TC-4 (Qt Test): One that fails, and files that exist.
