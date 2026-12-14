---
id: DLG-EXPORT-04.CR-1
target: DLG-EXPORT-04
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: adf4224fb1cc
to: 7053053800bb
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,21 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/output"
+@Screen(title: "Import", id: "DLG-EXPORT-04", device: .fit, chrome: "windows", window: "dialog")
+
+VStack(alignment: .leading, spacing: 14) {
+  HStack(spacing: 8) {
+    HStack(spacing: 14) { Text("bracket.stl · 1 mesh").bold(); Text("80 × 40 × 12 mm") }.id("E1"); Callout(1)
+  }
+  FormLayout {
+    FormRow("Bring in as:") {
+      HStack(spacing: 14) { RadioButton("Part").disabled(); RadioButton("Reference", checked: true); Text("A mesh has no exact faces to change").foregroundStyle(.secondary) }.id("E2")
+      Callout(2)
+    }
+    FormRow("The file's units:") { ComboBox(items: ["Millimetres", "Inches"], currentText: "Millimetres").frame(width: 150).id("E3"); Callout(3) }
+  }
+  HStack(spacing: 8) { Text("Preview").bold(); Callout(4) }
+  Image("DLG-EXPORT-04/preview.svg").resizable().frame(width: 516, height: 294).id("E4")
+  HStack(spacing: 8) { Spacer(); HStack(spacing: 8) { PushButton("Cancel"); PushButton("Import", default: true).state(.focused) }.id("E5"); Callout(5) }
+}
+.padding(16).frame(width: 548)
--- /dev/null
+++ b/preview.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 460 262" width="460" height="262" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="460" height="262" fill="#f7f8fa"/><g opacity=".75"><path d="M277.3 151.6L270.6 154.2L270.6 129L277.3 126.4z" fill="#c8cdd2" stroke="#c8cdd2" stroke-width="0.8" /><path d="M270.6 154.2L262.7 155.1L262.7 129.9L270.6 129z" fill="#bfc5ca" stroke="#bfc5ca" stroke-width="0.8" /><path d="M262.7 155.1L254.9 154.2L254.9 129L262.7 129.9z" fill="#b3b9c0" stroke="#b3b9c0" stroke-width="0.8" /><path d="M254.9 154.2L248.2 151.6L248.2 126.4L254.9 129z" fill="#aab1b8" stroke="#aab1b8" stroke-width="0.8" /><path d="M248.2 151.6L131.8 84.4L131.8 59.2L248.2 126.4z" fill="#a9b0b7" stroke="#a9b0b7" stroke-width="0.8" /><path d="M131.8 84.4L127.3 80.5L127.3 55.3L131.8 59.2z" fill="#a9b0b7" stroke="#a9b0b7" stroke-width="0.8" /><path d="M127.3 80.5L125.8 76L125.8 50.8L127.3 55.3z" fill="#a9b0b7" stroke="#a9b0b7" stroke-width="0.8" /><path d="M327 118L325.4 122.5L325.4 97.3L327 92.8z" fill="#c9ced3" stroke="#c9ced3" stroke-width="0.8" /><path d="M325.4 122.5L320.9 126.4L320.9 101.2L325.4 97.3z" fill="#c9ced3" stroke="#c9ced3" stroke-width="0.8" /><path d="M320.9 126.4L277.3 151.6L277.3 126.4L320.9 101.2z" fill="#c9ced3" stroke="#c9ced3" stroke-width="0.8" /><path d="M277.3 126.4L270.6 129L262.7 129.9L254.9 129L248.2 126.4L131.8 59.2L127.3 55.3L125.8 50.8L127.3 46.3L131.8 42.4L175.5 17.2L182.1 14.6L190 13.7L197.9 14.6L204.5 17.2L320.9 84.4L325.4 88.3L327 92.8L325.4 97.3L320.9 101.2z" fill="#e3e6e9" stroke="#6b7278" stroke-width="1.3" /><path d="M190 50.8L186.3 52.4L181.9 53.3L177.3 53.4L172.9 52.7L169 51.2L166 49.2L164.2 46.8L163.7 44.1L164.6 41.5L166.7 39.2L170 37.3L174.1 36.1L178.7 35.6L183.2 35.9L187.5 37L190.9 38.8L193.3 41L194.4 43.6L194.2 46.3L192.6 48.8z" fill="#8b939b" stroke="#6b7278" stroke-width="1.3" /><path d="M284.6 105.4L280.9 107L276.5 107.9L271.9 108L267.4 107.3L263.5 105.8L260.6 103.8L258.7 101.4L258.2 98.7L259.1 96.1L261.3 93.8L264.6 91.9L268.7 90.7L273.2 90.2L277.8 90.5L282 91.6L285.5 93.4L287.9 95.6L289 98.2L288.8 100.9L287.2 103.4z" fill="#8b939b" stroke="#6b7278" stroke-width="1.3" /><path d="M242.7 87.6L238.6 89.2L233.6 89.7L228.7 89.2L224.6 87.6L199.1 72.8L196.3 70.4L195.3 67.6L196.3 64.8L199.1 62.4L210 56L214.2 54.4L219.1 53.9L224 54.4L228.2 56L253.7 70.8L256.4 73.2L257.4 76L256.4 78.8L253.7 81.2z" fill="#8b939b" stroke="#6b7278" stroke-width="1.3" /></g><path d="M77.2 99.1L95.4 109.6L90 112.8L71.8 102.2z" fill="#222" stroke="#222" stroke-width="0.8" /><path d="M95.4 109.6L113.6 120.1L108.2 123.2L90 112.8z" fill="#fff" stroke="#222" stroke-width="0.8" /><path d="M113.6 120.1L131.8 130.6L126.3 133.8L108.2 123.2z" fill="#222" stroke="#222" stroke-width="0.8" /><path d="M131.8 130.6L150 141.1L144.5 144.2L126.3 133.8z" fill="#fff" stroke="#222" stroke-width="0.8" /><path d="M150 141.1L168.2 151.6L162.7 154.8L144.5 144.2z" fill="#222" stroke="#222" stroke-width="0.8" /><path d="M168.2 151.6L186.4 162.1L180.9 165.2L162.7 154.8z" fill="#fff" stroke="#222" stroke-width="0.8" /><path d="M186.4 162.1L204.5 172.6L199.1 175.8L180.9 165.2z" fill="#222" stroke="#222" stroke-width="0.8" /><path d="M204.5 172.6L222.7 183.1L217.3 186.2L199.1 175.8z" fill="#fff" stroke="#222" stroke-width="0.8" /><path d="M222.7 183.1L240.9 193.6L235.5 196.8L217.3 186.2z" fill="#222" stroke="#222" stroke-width="0.8" /><path d="M240.9 193.6L259.1 204.1L253.7 207.2L235.5 196.8z" fill="#fff" stroke="#222" stroke-width="0.8" /><text x="152.2" y="177.6" font-size="12" text-anchor="end" fill="#222" >100 mm</text><g transform="translate(24 22)"><rect y="8" width="18" height="13" rx="2" fill="#5b636b"/><path d="M4 8V5a5 5 0 0 1 10 0v3" fill="none" stroke="#5b636b" stroke-width="2.2"/></g></svg>
\ No newline at end of file
```
