---
id: DLG-SKETCH-06
title: Sketch origin
status: active
version: 0.16.0
rev: 0
maturity: draft
area: SKETCH
serves: [F-SKT-12]
satisfies: [F-SKT-12.AC4, F-SKT-12.AC5]
over: SCR-SKETCH-01
source: [SRC-43]
hash: b6e3aeaf5777
pins: [definition@0.11.0]
---

E1: X field | the origin's x in the sketch's own axes, in the project's units | a number, a parameter or a formula as SCR-PARAM-02 takes it; shows the plane's 0,0 as 0 until an origin is set
E2: Y field | the origin's y in the sketch's own axes, in the project's units | as E1; on the Front plane its label reads Z, and on the Right plane the labels read Y and Z, as the rulers' axis names (SCR-SKETCH-01.E17)
E3: Reset button | fixed label | puts the origin back at the plane's 0,0 and closes the dialog
E4: Done button | fixed label | keeps the origin as typed and closes the dialog
S1: state refused: a field holds something that is not a number, a parameter or a formula → the field is red with its reason under it, and the origin stays as it was
S2: state unchanged: the fields equal the origin now in force → Done only closes
I1: entry: Set origin… in the right-click menu of the origin mark, a point or an empty place of the sketch (SCR-SKETCH-01.I21), opened beside the point clicked inside the view, with the fields holding the origin in force
I2: Enter or Done sets the origin as one undo step and moves no shape; the rulers count from it at once; Esc or a click elsewhere changes nothing
A1: focus starts in E1; Tab moves to E2, Reset and Done; the fields are announced with their axis name
<!-- file: canvas.svg -->
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 682" width="904" height="682" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="682" fill="#f7f8fa"/><path d="M50 50V650M80 50V650M110 50V650M140 50V650M170 50V650M200 50V650M230 50V650M260 50V650M290 50V650M320 50V650M350 50V650M380 50V650M410 50V650M440 50V650M470 50V650M500 50V650M530 50V650M560 50V650M590 50V650M620 50V650M650 50V650M680 50V650M710 50V650M740 50V650M770 50V650M800 50V650M830 50V650M860 50V650M50 50H860M50 80H860M50 110H860M50 140H860M50 170H860M50 200H860M50 230H860M50 260H860M50 290H860M50 320H860M50 350H860M50 380H860M50 410H860M50 440H860M50 470H860M50 500H860M50 530H860M50 560H860M50 590H860M50 620H860M50 650H860" stroke="#e1e5ea" fill="none"/><path d="M130 170H590a30 30 0 0 1 30 30V470a30 30 0 0 1 -30 30H130a30 30 0 0 1 -30 -30V200a30 30 0 0 1 30 -30z" stroke="#1b1f23" stroke-width="2.4" fill="#dfe9f5" stroke-linejoin="round"/><circle cx="130" cy="200" r="9" stroke="#1b1f23" stroke-width="2" fill="#f7f8fa"/><circle cx="130" cy="470" r="9" stroke="#1b1f23" stroke-width="2" fill="#f7f8fa"/><circle cx="590" cy="200" r="9" stroke="#1b1f23" stroke-width="2" fill="#f7f8fa"/><circle cx="590" cy="470" r="9" stroke="#1b1f23" stroke-width="2" fill="#f7f8fa"/><path d="M100 556H620M100 505V561M620 505V561" stroke="#56606a" stroke-width="1" fill="none" stroke-linejoin="round"/><path d="M100 556L108.0 559.2L108.0 552.8z" fill="#56606a"/><path d="M620 556L612.0 552.8L612.0 559.2z" fill="#56606a"/><rect x="342.2" y="545" width="35.6" height="22" rx="3" fill="#fff" stroke="none"/><text x="360.0" y="560.5" text-anchor="middle" fill="#222" font-size="13">120</text><path d="M66 170V500M95 170H61M95 500H61" stroke="#56606a" stroke-width="1" fill="none" stroke-linejoin="round"/><path d="M66 170L69.2 178.0L62.8 178.0z" fill="#56606a"/><path d="M66 500L62.8 492.0L69.2 492.0z" fill="#56606a"/><rect x="51.8" y="324.0" width="28.4" height="22" rx="3" fill="#fff" stroke="none"/><text x="66" y="339.5" text-anchor="middle" fill="#222" font-size="13">65</text><path d="M250 250H470V400H250zM160 300h50v50h-50z" stroke="#8a929a" stroke-width="1.6" fill="none" stroke-linejoin="round" stroke-dasharray="2 3"/><circle cx="545" cy="295" r="13" stroke="#8a929a" stroke-width="1.6" fill="none" stroke-dasharray="2 3"/><circle cx="575" cy="325" r="13" stroke="#8a929a" stroke-width="1.6" fill="none" stroke-dasharray="2 3"/><circle cx="545" cy="355" r="13" stroke="#8a929a" stroke-width="1.6" fill="none" stroke-dasharray="2 3"/><circle cx="515" cy="325" r="13" stroke="#8a929a" stroke-width="1.6" fill="none" stroke-dasharray="2 3"/><path transform="translate(470 400)" d="M0 0V17L4 13.5L7 20L10 18.7L7 12.3H12z" fill="#fff" stroke="#111" stroke-width="1.2"/></svg>
<!-- no newline -->
<!-- file: mockup.mockitdown -->
import QtWidgets
import "hackcad/shell"
import "hackcad/sketch"
@Screen(title: "pocket arcade — HackCAD", id: "DLG-SKETCH-06", device: .wide)

SketchWindow() tools: {
  SketchTools(); Spacer(); FinishSketch()
} left: {
  Label("Model tree")
  TabWidget(selection: "Sketches") {
    Tab("Parts") { Label("") }
    Tab("Sketches") {
      VStack(alignment: .leading, spacing: 8) {
        SketchCard(picture: "SCR-SKETCH-06/openings.svg", name: "Case openings", part: "Case", used: "Used 3 times", selected: true)
        SketchCard(picture: "SCR-SKETCH-06/board.svg", name: "Board outline", part: "Main board", used: "Used 2 times")
        SketchCard(picture: "SCR-SKETCH-06/grid.svg", name: "Button grid 2×2", part: "Main board", used: "Used 2 times")
        Spacer()
      }
    }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Hardware"); ListWidgetItem("Printer parts"); ListWidgetItem("Storage") }
} viewport: {
  CanvasStage(picture: "DLG-SKETCH-06/canvas.svg") {
    Popup(width: 300) {
      Text("Sketch origin").bold()
      Text("Counts from the plane's 0,0 until you set one").font(.caption)
      HStack(spacing: 8) { Label("X"); LineEdit("40").frame(width: 90).id("E1"); Label("Y"); LineEdit("25").frame(width: 90).id("E2"); Callout(1) }
      HStack(spacing: 8) { PushButton("Reset").id("E3"); PushButton("Done").id("E4"); Spacer() }
    }
    .position(x: 684, y: 510)
  }
} hint: {
  Label("")
  Spacer()
  ShowToggle()
} right: {
  RulesPanel(count: 4) {
    Text("Board outline").bold(); RuleRow(glyph: "—", rule: "Top edge is horizontal"); RuleRow(glyph: "|", rule: "Right edge is vertical"); RuleRow(glyph: "↔", rule: "Width is 120"); RuleRow(glyph: "↕", rule: "Height is 65")
  }
} history: {
  Step(label: "Case shell"); Step(label: "Sketch: board outline", state: "active"); RollbackBar()
} status: {
  Label("Fully defined")
}
<!-- file: prose.md -->
Type where the sketch's zero should be. The numbers are in the sketch's own axes and the project's units, counted from the plane's own 0,0 (the centre of the face for a sketch on a face). Nothing you drew moves; only what the rulers, typed coordinates and dimensions to the origin count from.
