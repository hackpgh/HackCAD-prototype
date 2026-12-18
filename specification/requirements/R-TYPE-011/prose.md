**Requirement.** With pictures shown, each tool is a card with a before-and-after picture, its name and a short description; the bar is 65 px taller (70 px in the macOS window). With pictures hidden, tools are compact buttons, and resting the pointer on one for half a second shows the same card. Pictures show by default with guided mode on. Once a member has clicked "Show tool pictures" or "Hide tool pictures" on the toolbar, or "Show step pictures" or "Hide step pictures" on the history timeline, that choice applies to both. When every tool on the visible bar has been used 20 times, the app offers once to hide the pictures. It never asks again and never switches by itself.

**Rationale.** Pictures explain a tool faster than words, but cost room that experienced members want (UF-109).

**Verification.** Qt Test with a simulated use count.
