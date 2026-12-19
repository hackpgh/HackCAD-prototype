**Requirement.** A double-click on a name in the model tree or the Sketches tab renames it in place, as F2 and Rename in the row's menu do; Enter keeps it, Esc keeps the old one. An empty or taken name is refused with its reason under the field. One undo takes a rename back, and the name changes everywhere at once. A sketch opens from the lists with Enter or Edit sketch; the history bar and the sketch drawn in the 3D view still open it on a double-click.

**Rationale.** Testers expected a double-click on the name to rename it, as in a file browser, and could not tell their sketches apart (SRC-41). The core already had rename_part and rename_feature; only the history bar used them. Names are compared without letter case, so "Lid" and "lid" do not stand side by side in a list; parts and steps have separate name spaces because a step's name is used inside its part's history and a part's name in parameters and exports.

**Verification.** Qt Test on the model tree and the Sketches tab with simulated double-clicks and keys, reading the names in each place.

**As built (#269).** The shell compares the field with the old name and sends no command when they are the same, so no empty undo step is made; the commands themselves still accept the same name. The Name field of R-APP-029 named in C8 is built by #264 and renames with the same command and reasons.
