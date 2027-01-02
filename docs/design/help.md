# Guided mode, hints, tutorial, problem reports

## Use cases

### UC-HELP-01 Make a part with guidance { #uc-help-01 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-SHELL-02](shell.md#scr-shell-02), [SCR-HELP-01](#scr-help-01), [SCR-HELP-02](#scr-help-02) | [FL-HELP-01](#fl-help-01) |

**Serves.** [F-TYPE-4](../definition/features/type.md#f-type-4-guided-mode), [F-APP-4](../definition/features/app.md#f-app-4-hints-error-coach-and-built-in-tutorial) · **Satisfies.** F-TYPE-4.AC1, F-TYPE-4.AC2, F-APP-4.AC1

**Goal.** Use an unfamiliar tool correctly the first time.

**Preconditions.**

1. Guided mode is on.

**Trigger.** The member opens an empty project or starts a tool.

**Main success scenario.**

1. SCR-HELP-01 says "Click a plane or a face to start"; the member clicks the top plane and presses S.
2. The member draws a shape; the hint moves on to the next action.
3. The member starts a tool with several steps; SCR-HELP-02 lists them and ticks each one as it is done.
4. After three uses of a tool its hint is shorter; after six it no longer shows.

**Alternatives and exceptions.**

- **3a** the member does the steps in another order → the card marks the first one not yet done
- **4a** the member wants the hints back → Help ▸ Reset hints

**Postconditions and record.** The part is made, and the member's progress with each tool is stored in their profile.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-HELP-02 Build a first part in the tutorial { #uc-help-02 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-SHELL-01](shell.md#scr-shell-01), [SCR-HELP-04](#scr-help-04) | [FL-HELP-02](#fl-help-02) |

**Serves.** [F-APP-4](../definition/features/app.md#f-app-4-hints-error-coach-and-built-in-tutorial) · **Satisfies.** F-APP-4.AC4, F-APP-4.AC5

**Goal.** Build a real part in about 10 minutes without any experience.

**Preconditions.**

1. HackCAD is open on the start screen.

**Trigger.** The member clicks the "10-minute tutorial" card.

**Main success scenario.**

1. On SCR-SHELL-01 the member selects "3D print" and clicks "Start" on the tutorial card, which says "Make a phone stand".
2. SCR-HELP-04 shows the first step and rings the control to use.
3. The member does the step; it ticks and the next one appears.
4. After the last step the member clicks "Export it" or "Start your own".

**Alternatives and exceptions.**

- **3a** the member does not understand → "Show me" plays the step
- **3b** the member does something else → the panel offers to undo to the last step
- **3c** the member leaves → the project is kept and the start screen offers to continue

**Postconditions and record.** A finished part that the member made, saved as an ordinary project.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-HELP-03 Repair a failed step { #uc-help-03 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-SHELL-02](shell.md#scr-shell-02), [SCR-HELP-03](#scr-help-03) | [FL-HELP-03](#fl-help-03) |

**Serves.** [F-APP-4](../definition/features/app.md#f-app-4-hints-error-coach-and-built-in-tutorial) · **Satisfies.** F-APP-4.AC2, F-APP-4.AC3

**Goal.** Understand why a step failed and get the model building again.

**Preconditions.**

1. The project has a fillet that depends on an earlier sketch.

**Trigger.** A change makes the fillet impossible.

**Main success scenario.**

1. The feature turns red in SCR-SHELL-02, later ones turn grey, and the last good model stays in view.
2. SCR-HELP-03 says "Fillet too large for this edge", gives the measured cause and offers "Try 1.5 mm" and "Edit fillet".
3. The member clicks "Try 1.5 mm"; the model rebuilds and the card closes.

**Alternatives and exceptions.**

- **2a** the edge no longer exists → the coach asks for it again and highlights the closest match
- **3a** the member wants to continue first → "Suppress" skips the feature for now
- **3b** the member closes the card → the feature stays red and other work can go on

**Postconditions and record.** The model builds to the end of its history, or the failed step is knowingly skipped.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-HELP-04 Report a problem as a tester { #uc-help-04 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-HELP-01](#dlg-help-01), [DLG-HELP-02](#dlg-help-02) | [FL-HELP-04](#fl-help-04) |

**Serves.** [F-APP-3](../definition/features/app.md#f-app-3-problem-reports-from-inside-the-app) · **Satisfies.** F-APP-3.AC1, F-APP-3.AC2, F-APP-3.AC3

**Goal.** Tell the developers what went wrong in under a minute.

**Preconditions.**

1. The tester has a GitHub token for the repository.

**Trigger.** Something does not work as expected.

**Main success scenario.**

1. Once only, the tester opens DLG-HELP-02, pastes the token and clicks "Save token".
2. The tester chooses Help ▸ Report a problem, types a title and notes in DLG-HELP-01, and reads the preview.
3. The tester clicks "Send report" and sees the number of the new issue.

**Alternatives and exceptions.**

- **1a** GitHub rejects the token → nothing is stored and the page says so
- **3a** there is no network → the text is kept for "Try again", or copied with "Copy report"
- **3b** the token has expired → "Change token" opens the settings and the text is kept

**Postconditions and record.** An issue labelled `tester-report` exists in the repository under the tester's own name.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

## Flows

### FL-HELP-01 When a hint shows { #fl-help-01 }

Use case [UC-HELP-01](#uc-help-01) · screens [SCR-SHELL-02](shell.md#scr-shell-02), [SCR-HELP-01](#scr-help-01), [SCR-HELP-02](#scr-help-02)

**Flow chart.**

```mermaid
flowchart TD
  N1(["A tool starts"])
  N2{"Is there an error or a question?"}
  N3(["Always show it"]):::done
  N4{"Is guided mode on?"}
  N5{"Successful uses of this tool?"}
  N6(["No hint"]):::done
  N7(["Full sentence with shortcut"]):::done
  N8(["Short form"]):::done
  N1 --> N2
  N2 -- "yes" --> N3
  N2 -- "no" --> N4
  N4 -- "yes" --> N5
  N4 -- "no" --> N6
  N5 -- "0 to 2" --> N7
  N5 -- "3 to 5" --> N8
  N5 -- "6 or more" --> N6
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** A successful use is a commit that was not undone straight away. Each tool counts for itself.

### FL-HELP-02 Tutorial step { #fl-help-02 }

Use case [UC-HELP-02](#uc-help-02) · screens [SCR-SHELL-01](shell.md#scr-shell-01), [SCR-HELP-04](#scr-help-04)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Step appears and its control is ringed"])
  N2{"What does the member do?"}
  N3["Tick the step"]
  N4["Offer to undo to the last step"]
  N5["Play the step without doing it"]
  N6["Do the step for the member"]
  N7{"Last step?"}
  N8(["Part finished; offer export or a new project"]):::done
  N9(["Project kept; start screen offers to continue"]):::done
  N1 --> N2
  N2 -- "the step" --> N3
  N2 -- "something else" --> N4
  N2 -- "Show me" --> N5
  N2 -- "Skip step" --> N6
  N2 -- "leave" --> N9
  N3 --> N7
  N4 --> N2
  N5 --> N2
  N6 --> N7
  N7 -- "yes" --> N8
  N7 -- "no" --> N1
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** A step counts as done when the model has the result the step asks for, however the member got there.

### FL-HELP-03 From failure to fix { #fl-help-03 }

Use case [UC-HELP-03](#uc-help-03) · screens [SCR-SHELL-02](shell.md#scr-shell-02), [SCR-HELP-03](#scr-help-03)

**Flow chart.**

```mermaid
flowchart TD
  N1(["A feature fails to build"])
  N2{"Was a reference lost?"}
  N3["Ask for the edge or face again; highlight the closest"]
  N4{"Is there a value that works?"}
  N5["Offer it as a button"]
  N6["Offer another tool or Edit"]
  N7{"Member's choice?"}
  N8(["Feature builds; later steps rebuild"]):::done
  N9(["Feature skipped, kept in the history"]):::done
  N10(["Feature stays red; other work continues"]):::done
  N1 --> N2
  N2 -- "yes" --> N3
  N2 -- "no" --> N4
  N3 --> N8
  N4 -- "yes" --> N5
  N4 -- "no" --> N6
  N5 --> N7
  N6 --> N7
  N7 -- "a fix" --> N8
  N7 -- "Suppress" --> N9
  N7 -- "close the card" --> N10
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** The value offered is always one that has been tried and found to build.

### FL-HELP-04 Sending a report { #fl-help-04 }

Use case [UC-HELP-04](#uc-help-04) · screens [DLG-HELP-01](#dlg-help-01), [DLG-HELP-02](#dlg-help-02)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Help menu opens"])
  N2{"Is a token stored?"}
  N3(["No Report a problem item"]):::done
  N4["Write title and notes; read the preview"]
  N5{"Send?"}
  N6["Create the issue"]
  N7{"Did GitHub accept it?"}
  N8(["Issue number shown"]):::done
  N9["Change the token; text is kept"]
  N10["Try again or copy the report"]
  N11(["Nothing sent"]):::done
  N1 --> N2
  N2 -- "yes" --> N4
  N2 -- "no" --> N3
  N4 --> N5
  N5 -- "Send report" --> N6
  N5 -- "Cancel" --> N11
  N6 --> N7
  N7 -- "yes" --> N8
  N7 -- "token refused" --> N9
  N7 -- "no network or busy" --> N10
  N9 --> N5
  N10 --> N5
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** At no point is the tester's text lost while HackCAD is open.

## Screens

### DLG-HELP-01 Report a problem { #dlg-help-01 }

**Kind:** — · **Use cases:** [UC-HELP-04](#uc-help-04) · **Status:** draft

**Purpose.** A short form with nothing hidden: the preview is the whole report. The system details cannot be edited in the form, so what the developer reads is reliable. A tester who does not want to share them can cancel.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
@Screen(title: "Report a problem", id: "DLG-HELP-01", device: .fit, chrome: "windows", window: "dialog")

VBoxLayout(alignment: .leading, spacing: 10) {
  HStack(spacing: 8) { Label("Title"); Callout(1) }
  LineEdit("Fillet fails on the lip of the phone stand").state(.focused).id("E1")
  HStack(spacing: 8) { Label("What happened?"); Callout(2) }
  PlainTextEdit(plainText: "I picked the short edge at the front of the lip and typed 2 mm.\nI expected a round edge. The fillet turned red and the edge stayed sharp.", rows: 4).id("E2")
  HStack(spacing: 8) { Label("This will be posted"); Callout(3) }
  VStack(alignment: .leading, spacing: 5) {
    Text("Fillet fails on the lip of the phone stand").bold()
    Text("I picked the short edge at the front of the lip and typed 2 mm. I expected a round edge. The fillet turned red and the edge stayed sharp.")
    Text("### System")
    Text("App: 0.1.0 (build 214)")
    Text("System: Windows 11, x86_64")
    Text("Graphics: Intel(R) UHD Graphics, driver 31.0.101")
    Text("Workspace: Model")
    Text("Label: tester-report")
    Text("Repository: hackpgh/HackCAD-prototype")
  }
  .padding(10).frame(maxWidth: .infinity, alignment: .leading).border(.separator).id("E3").ref("F-APP-3.AC1")
  HStack(spacing: 8) {
    Spacer()
    PushButton("Cancel").id("E5"); Callout(5)
    PushButton("Send report", default: true).id("E4").ref("F-APP-3.AC3"); Callout(4)
  }
}
.padding(16).frame(width: 600)
```

**States.**

- state sending: → "Sending…"; the fields are locked and Cancel stops the sending
- state sent: → "Thanks! Report #‹n› was created" with "Open it" and "Close"
- state no network: → "Can't reach GitHub. Your text is safe" with "Try again" and "Copy report"
- state token refused: → "GitHub didn't accept your token. It may have expired" with "Change token" (DLG-HELP-02) and "Copy report"
- state repository not found: → "Can't find ‹repository›, or your token can't see it" with "Open settings"
- state too many requests: → "GitHub asks us to wait until ‹time›" with "Copy report"
- state server error: → "GitHub had a problem (‹status›). Your text is safe" with "Try again" and "Copy report"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| "Title" field | typed by the tester | one line; a counter shows from 200 of 256 characters |
| "What happened?" field | typed by the tester | several lines; placeholder "What did you do, what did you expect, what happened instead?" |
| "This will be posted" preview | the report | the complete text: title, notes, version and build, system, graphics card and driver, workspace, label and repository |
| "Send report" button | — | enabled once the title has text |
| "Cancel" button | — | — |

</div>

**Entry and exit.**

- entry: Help ▸ Report a problem, which is in the menu only when a token is set
- E3 updates as the tester types
- Esc closes; text not yet sent is kept until it is sent or HackCAD closes

### DLG-HELP-02 Tester reports settings { #dlg-help-02 }

**Kind:** — · **Use cases:** [UC-HELP-04](#uc-help-04) · **Status:** draft

**Purpose.** Reports are for testers, so the setting is out of the way of other members. The app never writes the token to a file, even when the computer has no credential store.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/help"
@Screen(title: "Settings", id: "DLG-HELP-02", device: .fit, chrome: "windows", window: "dialog")

HStack(alignment: .top, spacing: 16) {
  VStack(alignment: .leading, spacing: 6) {
    PageRow(name: "Appearance"); PageRow(name: "Navigation"); PageRow(name: "Learning"); PageRow(name: "Files"); PageRow(name: "Tester reports", current: true); PageRow(name: "Network")
    Spacer()
  }
  .padding(8).frame(width: 150, height: 270).background(.surface).border(.separator)
  VStack(alignment: .leading, spacing: 12) {
    Text("Tester reports").font(.headline)
    HStack(alignment: .top, spacing: 8) {
      VStack(alignment: .leading, spacing: 5) {
        Text("For testers: send problem reports straight to the developers. You need a GitHub token for the repository with Issues: read and write")
        Link("How to make a token", destination: "#")
      }
      .id("E1")
      Callout(1)
    }
    HStack(spacing: 8) { Label("Repository").frame(width: 72); LineEdit("hackpgh/HackCAD-prototype").frame(width: 300).id("E2"); Callout(2) }
    HStack(spacing: 8) { Label("Token").frame(width: 72); LineEdit("", echoMode: .password).frame(width: 300).id("E3"); Callout(3) }
    Text("A token is saved on this computer").foregroundStyle(.secondary).padding(.leading, 80)
    HStack(spacing: 8) {
      PushButton("Save token", default: true).id("E4").ref("F-APP-3.AC2"); Callout(4)
      PushButton("Remove token").id("E5"); Callout(5)
    }
    Text("✓ Ready. Help ▸ Report a problem is now in the menu").foregroundStyle(.green)
    Spacer()
  }
  .frame(width: 470, height: 270)
}
.padding(16).frame(width: 670)
```

**States.**

- state saved: → a green check mark, "Ready. Help ▸ Report a problem is now in the menu"
- state token rejected: → "GitHub didn't accept this token"; nothing is stored
- state offline: → "Can't check the token now. Save it anyway?" with "Save" and "Cancel"
- state no credential store: → "This computer has no safe place for the token, so reports are off"
- state bad repository name: → "Use the form owner/name"
- state checking: → "Checking the token with GitHub…"; the token field is locked meanwhile
- state repository not found: → "Can't find ‹repository›, or this token can't see it"; nothing is stored

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Line "For testers: send problem reports straight to the developers. You need a GitHub token for the repository with Issues: read and write" | — | with a "How to make a token" link |
| "Repository" field | the configuration | `hackpgh/HackCAD-prototype` at first; owner/name |
| "Token" field | typed or pasted | shown as dots; empty when one is stored, with "A token is saved on this computer" |
| "Save token" button | — | tests the token, then stores it |
| "Remove token" button | the credential store | only when one is stored |

</div>

**Entry and exit.**

- entry: Settings ▸ Tester reports
- "Remove token" acts at once and hides the menu item

### SCR-HELP-01 Hint bar { #scr-help-01 }

**Kind:** — · **Use cases:** [UC-HELP-01](#uc-help-01) · **Status:** draft

**Purpose.**

One sentence on what to do next. It also carries small choices that belong to the active tool, so no dialog is needed. Questions and failures are information, not instruction, so they stay after the hints have faded.

**As built (#140).** A hint is what the member learns to do without, so it gets shorter and then goes as the tool is used. Counts belong to the member and are kept for each tool; Help ▸ "Reset hints" starts them again. The hint of the eccentric spacer and the note on belt tension are counted in the same way, by how often such a kit was inserted or such an idler made. The picture of the spacer shows more offset than a real spacer has, so that it can be seen.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/help"
@Screen(title: "phone stand — HackCAD", id: "SCR-HELP-01", device: .wide)

ZStack(alignment: .topLeading) {
  AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", saved: "Unsaved changes", units: "mm · 0.01", selected: "1 edge") tools: {
    ToolButton("Parameters"); ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Fillet", checked: true); ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Mirror"); ToolButton("Insert part")
  } left: {
    Label("Model tree")
    TabWidget(selection: "Parts") {
      Tab("Parts") { TreeWidget { TreeWidgetItem("Stand") { ProcessChip(process: "print", on: true) }.selected() } }
      Tab("Sketches") { Label("") }
    }
    .frame(maxHeight: .infinity)
    Label("Library")
    ListWidget { ListWidgetItem("Hardware") }
  } viewport: {
    Viewport(picture: "SCR-HELP-01/viewport.svg", cube: "shared/cube-iso.svg")
  } right: {
    Label("Fillet").bold()
    VBoxLayout(spacing: 10) {
      FormLayout { FormRow("Radius:") { LineEdit("2 mm").state(.focused) } }
      Text("the largest that fits the 3 mm wall").foregroundStyle(.secondary).id("E4"); Callout(4)
      Spacer()
      HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
    }
    .padding(6).frame(maxHeight: .infinity)
  } history: {
    Step(label: "Sketch 1"); Step(label: "Extrude 1"); Step(label: "Fillet 1", state: "failed"); Step(label: "Fillet 2 · preview", state: "active"); RollbackBar()
  }
  .frame(height: 866)
  At(x: 1000, y: 842) {
    HStack(spacing: 6) { Callout(3); Label("1 step to check").id("E3") }
  }
  At(x: 258, y: 736) {
    VStack(alignment: .leading, spacing: 6) {
      HStack(spacing: 8) {
        Text("Select the matching one too? · F").id("E1").ref("F-APP-4.AC1"); Callout(1)
        HStack(spacing: 4) { PushButton("Yes"); PushButton("No"); PushButton("Always") }.id("E2"); Callout(2)
        Spacer()
      }
    }
    .padding(8).frame(width: 902).background(.surface).border(.separator)
  }
}
```

**States.**

- state no tool, nothing selected: → the first action for this workspace, such as "Press S, then click a plane or a face to start a sketch" in an empty project, and "Click to select · Drag turns the view · Option + drag moves it · Shift + drag for a box" otherwise
- state learned: the tool was used three to five times → a short form without the shortcut: the text of the first open step of its card, such as "Click the edges to round", and "Press Enter to finish" when all are done; used six times or more → no hint, except that the short form stays while the tool waits for a click without which it cannot go on; hints of a workspace and of drawing in a sketch do not fade
- state known: guided mode is off → no hint, except where the mode needs one, which is then the full one however often the tool was used
- state slow preview: → "Large model: the preview updates when you let go" (not built yet)
- state illustrated hint: the tool has an animation or a note, such as an eccentric spacer → a small picture plays twice left of the sentence and stays at its end, and a click plays it again; it shows with the V-wheel kit that has an eccentric spacer, just inserted or selected while no tool is on; the note on belt tension has no picture

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Hint sentence with its shortcut, such as "Click a flat face or a plane to sketch on · Esc ends it · S" | the active tool, its state and the selection | one sentence of at most 90 characters in the hint row of SCR-SHELL-02, at the bottom of the viewport above the timeline; while a tool is active its shortcut follows " · " at the end |
| Choice buttons inside the bar | the active tool | up to three small buttons right of the sentence, such as "Yes · No · Always" for "Select the matching one too?"; the tool hears which one is clicked; the note on belt tension has "Twang test", which opens the help topic; no tool asks a question here yet |
| Coach line | the last failure | not built: the coach opens as the card DLG-MODEL-01 (SCR-HELP-03), and the status bar says "1 step to check" |
| Reason of a recommendation | the value that HackCAD recommends | one line under the value in the properties panel, such as "fits the M3 screw"; it goes when the member types a value of their own |

</div>

**Entry and exit.**

- entry: always present in SCR-SHELL-02
- the sentence changes as soon as the step it asks for is done
- F1 opens the help topic of the active tool (not built yet)

### SCR-HELP-02 Step card { #scr-help-02 }

**Kind:** — · **Use cases:** [UC-HELP-01](#uc-help-01) · **Status:** draft

**Purpose.**

For tools with more than one step, such as joinery, splitting for the bed and CAM operations. The card observes the member's work; it never blocks them.

**As built (#140).** Each tool of the toolbar that needs more than one thing has a list; tools that are done in one click, and lists that are only read, have none. Drawing tools in a sketch, cuts of a milling job, the tools on a board page and the panels of an assembly are not tools of their own here, so they have no card yet. In a narrow window the properties open only when something is selected, and the card with them.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/help"
@Screen(title: "bookshelf — HackCAD", id: "SCR-HELP-02", device: .wide)

AppWindow(type: "Woodworking", saved: "Saved", units: "in · 1/32", selected: "1 part selected", hint: "Choose the joint") tools: {
  ToolButton("Sketch"); ToolButton("Push-pull"); ToolButton("Cut from stock"); ToolButton("Joinery", checked: true); ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Insert part")
} left: {
  Label("Model tree")
  TabWidget(selection: "Parts") {
    Tab("Parts") {
      TreeWidget {
        TreeWidgetItem("Side panel L") { ProcessChip(process: "cut", on: true) }.selected()
        TreeWidgetItem("Side panel R") { ProcessChip(process: "cut") }
        TreeWidgetItem("Shelf × 3") { ProcessChip(process: "cut") }
        TreeWidgetItem("Back panel") { ProcessChip(process: "CNC") }
        TreeWidgetItem("Shelf pins × 12") { ProcessChip(process: "bought") }
      }
    }
    Tab("Sketches") { Label("") }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Lumber"); ListWidgetItem("Sheet goods"); ListWidgetItem("Hardware") }
} viewport: {
  Viewport(picture: "SCR-HELP-02/viewport.svg")
} right: {
  Label("Properties")
  VBoxLayout(spacing: 10) {
    HStack(spacing: 8) { Text("Step 2 of 3 · Choose the joint").id("E2").ref("F-TYPE-4.AC2"); Callout(2); Spacer() }
    HStack(alignment: .top, spacing: 8) {
      StepCard(title: "Joinery", done: ["1 Click two parts that meet"], now: "2 Choose the joint", next: ["3 Type the sizes"]).id("E1").ref("F-TYPE-4.AC1")
      Callout(1)
    }
    FormLayout {
      FormRow("Depth:") { LineEdit("1/4 in") }
    }
    HStack(alignment: .top, spacing: 8) { Text("1/4 in deep: a third of the 3/4 in side panel").font(.caption).foregroundStyle(.secondary).id("E3"); Callout(3) }
    FormLayout {
      FormRow("Width:") { LineEdit("23/32 in") }
      FormRow("Fit:") { ComboBox(items: ["Snug", "Loose"], currentText: "Snug") }
    }
    Spacer()
    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Stock: plywood"); Step(label: "Sides"); Step(label: "Shelves"); Step(label: "Dado 1 · preview", state: "active"); RollbackBar()
}
```

**States.**

- state guided mode on, tool with several steps: → E1
- state learned: the tool has five or more steps and was used six times → E2 only
- state small panel: the list would take more than a quarter of the height of the panel → E2 instead, so that the fields stay in view
- state changing a step: an existing step of the history is opened again → no card
- state short tool: fewer than five steps and used six times → no card
- state guided mode off: → no card; E3 still shows

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Numbered steps of the active tool | the tool's step list | top of the properties panel; done steps have a check mark, the current one, which is the first that is open, is bold |
| Progress line, such as "Step 2 of 3 · Choose the joint" | the same list | a click opens the full card under it, and another closes it; "All steps done · Press Enter to finish" when nothing is open |
| Why line under a recommended value | the recommendation | such as "1/8 in bit: the smallest inside corner is 1/16 in" |

</div>

**Entry and exit.**

- entry: starting a tool with a step list while guided mode is on
- a step ticks when its result exists, not when a button is pressed; undoing it removes the tick. What was clicked in the view counts as soon as it is picked; a field counts once the member has set it and holds a value that can be used, so a value that was filled in and left as it was keeps its step open, which holds nothing up
- steps may be done in any order the tool allows; the card marks the first one not done

### SCR-HELP-03 Error coach { #scr-help-03 }

**Kind:** — · **Use cases:** [UC-HELP-03](#uc-help-03) · **Status:** draft

**Purpose.** Every failure is explained in the same order: what, why, and two ways on. It never takes over the window, because the member may want to carry on and fix it later. It never fades with guided mode.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/help"
@Screen(title: "phone stand — HackCAD", id: "SCR-HELP-03", device: .wide)

ZStack(alignment: .topLeading) {
  AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", saved: "Unsaved changes", units: "mm · 0.01", hint: "Click a plane or a face to start") tools: {
    ToolButton("Parameters"); ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Fillet"); ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Mirror"); ToolButton("Insert part")
  } left: {
    Label("Model tree")
    TabWidget(selection: "Parts") {
      Tab("Parts") {
        TreeWidget {
          TreeWidgetItem("⚠ Stand", expanded: true) { ProcessChip(process: "print")
            TreeWidgetItem("Sketch 1"); TreeWidgetItem("Extrude 1"); TreeWidgetItem("⚠ Fillet 1").foregroundStyle(.red)
          }
        }
      }
      Tab("Sketches") { Label("") }
    }
    .frame(maxHeight: .infinity)
    Label("Library")
    ListWidget { ListWidgetItem("Hardware") }
  } viewport: {
    Viewport(picture: "SCR-HELP-03/viewport.svg", cube: "shared/cube-iso.svg")
  } right: {
    Label("Properties")
    Label("Select something to see its settings").padding(6)
    Spacer()
  } history: {
    Step(label: "Sketch 1"); Step(label: "Extrude 1"); Step(label: "Fillet 1", state: "failed"); RollbackBar()
  }
  .frame(height: 866)
  At(x: 270, y: 600) {
    VStack(alignment: .leading, spacing: 10) {
      HStack(spacing: 8) { Text("⚠ Fillet 1 could not be built").font(.headline).foregroundStyle(.red).id("E1").ref("F-APP-4.AC2"); Callout(1); Spacer(); ToolButton("✕") }
      HStack(spacing: 8) { Text("The edge is 3 mm long and the radius is 2 mm").id("E2"); Callout(2) }
      Text("2 more after it").foregroundStyle(.secondary)
      HStack(spacing: 8) { PushButton("Try 1.5 mm", default: true).id("E3").ref("F-APP-4.AC3"); Callout(3); PushButton("Edit").id("E4"); Callout(4); PushButton("Suppress").id("E5"); Callout(5); PushButton("Undo last change") }
      HStack(spacing: 8) { PushButton("Details").id("E6"); Callout(6) }
    }
    .padding(12).frame(width: 420).background(.surface).border(.red, width: 2).cornerRadius(4).shadow(radius: 6)
  }
}
```

**States.**

- state no working value found: no size builds, or none was found in 0.9 s → E3 is hidden and the cause ends with what else helps, such as using a chamfer
- state lost reference: an edge or face no longer exists → the card's missing item (DLG-MODEL-01.E7) with "Pick an edge" or "Pick another"; the closest match is highlighted
- state several failures: → the first failed feature is shown with "2 more after it"; later ones are often solved by fixing it
- state fixed: → the card closes and the timeline returns to normal

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| What failed, such as "Fillet 1 could not be built" | the failed feature | the title of the card DLG-MODEL-01 (its E1), with the feature's name |
| Why, with the measured cause, such as "The edge is 3 mm long and the radius is 2 mm" | the failure's details | the cause of DLG-MODEL-01 (its E2): plain sentences, no codes; a failure the coach does not recognise gets a general explanation |
| First fix button, such as "Try 1.5 mm" | the largest tidy value that builds, tried in the evaluator | the default button of the card; applies it at once as one step that Undo takes back |
| Second fix button "Edit" | — | the card's Edit (DLG-MODEL-01.E4): opens the feature's fields, for a failed feature too |
| "Suppress" button | — | the card's Suppress (DLG-MODEL-01.E5): skips the feature and keeps it in the history |
| "Details" button | the technical message, such as "kernel_failure: BRep_API: command not done" | a toggle under the buttons; the text is hidden until it is pressed |

</div>

**Entry and exit.**

- entry: the card DLG-MODEL-01 opens on a failed feature as its I1 says; the coach is read beside the window and fills the card when it arrives
- E3's tooltip says the size is the largest that builds and that Undo takes it back (no preview yet)
- closing the card leaves the feature red and the rest of the model usable

### SCR-HELP-04 Interactive tutorial { #scr-help-04 }

**Kind:** — · **Use cases:** [UC-HELP-02](#uc-help-02) · **Status:** draft

**Purpose.**

A real project built in the real window, one step at a time. It uses the member's own clicks, so what is learned carries over directly. The ring is never the only sign: an arrow stands beside it and the text names the control.

Each tutorial has a project and a file of its own, so the member's work is not touched. When the member opens another project the tutorial ends, and the start screen offers to continue.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/help"
@Screen(title: "phone stand — HackCAD", id: "SCR-HELP-04", device: .wide)

AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", saved: "Saved", units: "mm · 0.01", selected: "1 region", hint: "Drag the arrow or type a distance, then press Enter") tools: {
  ToolButton("Parameters"); ToolButton("Sketch"); ToolButton("Extrude", checked: true); ToolButton("Fillet"); ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Mirror"); ToolButton("Insert part")
} left: {
  Label("Model tree")
  TabWidget(selection: "Parts") {
    Tab("Parts") { TreeWidget { TreeWidgetItem("Stand") { ProcessChip(process: "print", on: true) }.selected() } }
    Tab("Sketches") { Label("") }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Hardware") }
} viewport: {
  Viewport(picture: "SCR-HELP-04/viewport.svg", cube: "shared/cube-iso.svg")
} right: {
  VStack(alignment: .leading, spacing: 10) {
    VStack(alignment: .leading, spacing: 5) {
      HStack(spacing: 8) { Text("Make a phone stand").font(.headline); Callout(1) }
      HStack { Text("2 of 8"); Spacer(); Text("9 min left").foregroundStyle(.secondary) }
      ProgressBar(value: 12, textVisible: false)
    }
    .frame(maxWidth: .infinity).id("E1").ref("F-APP-4.AC4")
    HStack(alignment: .top, spacing: 8) {
      VStack(alignment: .leading, spacing: 5) {
        Text("✓ Draw the outline of the stand").foregroundStyle(.secondary)
        Text("Pull the outline up to a block").bold()
        Text("→ Type 25 for the height and press Enter.")
        Text("Why: Extrude gives a flat outline a height. Now it is a body that can be printed.").foregroundStyle(.secondary)
      }
      .id("E2")
      Spacer()
      Callout(2)
    }
    HStack(spacing: 8) { PushButton("Show me").id("E3"); Callout(3) }
    HStack(spacing: 8) { HStack(spacing: 8) { PushButton("Back"); PushButton("Skip step") }.id("E4"); Callout(4) }
    HStack(spacing: 8) { PushButton("Leave tutorial").id("E5"); Callout(5) }
  }
  .padding(8).frame(maxWidth: .infinity).background(.surface).border(.blue).cornerRadius(4)
  Label("Extrude").bold()
  VBoxLayout(spacing: 10) {
    FormLayout {
      FormRow("Profile:") { LineEdit("1 region") }
      FormRow("Distance:") { LineEdit("25 mm").state(.focused).highlight(color: .blue) }
      FormRow("Direction:") { ComboBox(items: ["One side", "Symmetric", "Two distances"], currentText: "One side") }
      FormRow("Operation:") { ComboBox(items: ["New body", "Join", "Cut", "Intersect"], currentText: "New body") }
    }
    Spacer()
    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Sketch 1"); Step(label: "Extrude 1 · preview", state: "active"); RollbackBar()
}
```

**States.**

- state step done: → a check mark with the name of the step, and the next step appears by itself; while an earlier step shows, "Skip step" is "Next"
- state off the path: the member did something else → "That's fine. To carry on: ‹step›" with "Undo to the last step"
- state finished: → "You made a phone stand" with "Export it", "Start your own" and "Try another"; "Leave tutorial" is "Close"
- state returning: the tutorial was left part-way → SCR-SHELL-01 shows "Continue · 2 of 8" and "Start again"
- state elsewhere: the control of the action cannot be used now (another workspace, a side of the part that is not seen, a timeline that is rolled back) → the action says the way back to it, and that is ringed

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Panel with the tutorial's name, progress ("2 of 8", a bar) and time left ("9 min left") | the tutorial file | docked at the right, above the properties; over the view while the right side is folded away |
| Step text: what the step makes, the one action to do now ("→ Press Finish sketch.") and one line on why ("Why: …") | the tutorial file | the action changes as the member goes on; its control has a ring and an arrow in the window, in a dialog too; the arrow keeps off this panel, unless the control is in it |
| "Show me" button | — | a drawn hand shows over the window where to click and what to type for the action, without doing it |
| "Back" and "Skip step" buttons | — | "Skip step" does the step for the member; "Back" shows an earlier step again and undoes nothing |
| "Leave tutorial" button | — | — |

</div>

**Entry and exit.**

- entry: the tutorial card on SCR-SHELL-01, or Help ▸ Tutorials
- leaving asks nothing; the project so far is kept as an ordinary project
- every tool works as usual during a tutorial; nothing is locked

## UX requirements

### UXR-HELP-001 What fades and what stays { #uxr-help-001 }

Instruction fades; information does not. "Learned" means six successful uses, the same count that stops the hints (assumed: the sources do not define it for step cards).

| | Statement |
|---|---|
| C1 | A tool's hints MUST shorten after three successful uses and stop after six, counted per tool and per member. |
| C2 | Help ▸ "Reset hints" MUST bring every hint back. |
| C3 | Step cards of tools with five or more steps MUST stay, reduced to a progress line once learned. |
| C4 | Error coach messages and Why lines MUST NOT fade. |
| C5 | Turning guided mode off MUST hide hints and step cards only; no tool, value or check disappears. |
| V1 | Using one tool six times removes its hint, leaves another tool's hint and leaves the error coach. |

### UXR-HELP-002 How messages are worded { #uxr-help-002 }

For example: "Fillet too large for this edge. The edge is 3 mm long. Try 1.5 mm · Edit fillet". The word list in C5 is assumed; it makes the tone testable.

| | Statement |
|---|---|
| C1 | A message MUST say what happened, then why, then what can be done, in words a newcomer knows. |
| C2 | An error message MUST include the measured values that caused it when there are any. |
| C3 | A failure MUST offer at least one action that moves the member on. |
| C4 | Technical text and codes MUST be behind "Details". |
| C5 | A message MUST NOT blame the member or use the words "invalid", "illegal" or "fatal". |
| V1 | A review of the message catalogue finds no message without an action and none of the listed words. |
