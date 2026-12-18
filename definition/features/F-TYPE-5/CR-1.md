---
id: F-TYPE-5.CR-1
target: F-TYPE-5
kind: clarification
version: 0.5.1
date: 2026-12-18
issue: "#232"
summary: "definition audit: criteria brought in line with what is built (#232)"
from: eb074771bdc8
to: 63342eb9c629
---

## Clauses

@ C2 edit
~ Pictures show [-by-]{+for+} [-default-]{+a new member, who starts in guided mode, to make the app friendly to newcomers; the member can hide them+} with [-guided-]{+"Hide+} [-mode-]{+tool+} [-and-]{+pictures"+} [-can-]{+(and+} [-be-]{+bring+} [-hidden-]{+them back with "Show tool pictures")+} for a compact view that still shows them on a short pause (UF-109). Should.
@ AC1 edit
~ [-With-]{+On first start, with+} guided mode [-on,-]{+on and nothing chosen,+} every tool offered [-has-]{+on the Model and tool-set toolbars shows+} a picture, a name and a description of three to five [-words-]{+words, and the toolbar has a button "Hide tool pictures"+} (SRC-21#p2) (UC-1).
@ AC2 edit
~ [-In-]{+After "Hide tool pictures",+} the {+tools are +}compact [-view,-]{+buttons, the toolbar is at least 40 px lower than before, and+} pausing on a tool for [-half-]{+500+} [-a-]{+ms,+} [-second-]{+but not 400 ms,+} shows the same {+card with its +}picture (UC-2).
@ AC3 edit
~ The offer to go compact appears once, [-after-]{+when+} [-each-]{+every+} tool{+ on the visible bar+} has been used {+at least +}20 times, and [-declining-]{+any+} [-it-]{+answer+} means it is not made [-again-]{+again; the app never switches between the two views by itself+} (UC-2).
@ AC4 edit
~ The choice{+ survives a restart and+} follows the member to other computers that share their [-profile-]{+profile; once made it holds whatever guided mode is set to, and it applies to the history timeline's pictures too+} (UC-2).

## Files

(none)
