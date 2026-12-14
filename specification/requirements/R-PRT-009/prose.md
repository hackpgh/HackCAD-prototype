**Requirement.** The Print tab brings the printing tools together: the chosen printer, what is loaded in its slots, the bodies to print with how many of each, and the plates. Its tools are Orient, Supports, Pack (Auto, or Pack variants) and Export 3MF. A tool that cannot be used is grey and says why, for example "Pick a printer first". Each body has a quantity from 1 to 999. To print none of a body, change its process. Without anything to print, the tab says so and leads back to Model. A body selected in Model is still selected here, and is shown on its plate.

**Rationale.** Printing has its own plates and exports, so it is a workspace of its own (SRC-16#p33). When the tab appears is settled by F-TYPE-3. The highest quantity is assumed.

**Verification.** Qt Test.
