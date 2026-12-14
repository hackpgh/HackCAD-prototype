---
id: DLG-LIB-04.CR-1
target: DLG-LIB-04
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 6abbbab0fe9f
to: c705a8baf716
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/bin.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 280 170" width="280" height="170" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="280" height="170" fill="#f1f3f5"/><path d="M126.0 48.5L205.7 94.5L167.8 116.4L88.2 70.4z" fill="#b9d5f4" stroke="#6b7278" stroke-width="1.4" stroke-linejoin="round" /><path d="M126.0 48.5L88.2 70.4L88.2 47.4L126.0 25.6z" fill="#aecff2" stroke="#6b7278" stroke-width="1.4" stroke-linejoin="round" /><path d="M126.0 48.5L205.7 94.5L205.7 71.5L126.0 25.6z" fill="#93bbe8" stroke="#6b7278" stroke-width="1.4" stroke-linejoin="round" /><path d="M166.8 72.1L129.0 94.0L129.0 74.4L166.8 52.6z" fill="#aecff2" stroke="#6b7278" stroke-width="1.4" stroke-linejoin="round" /><path d="M164.8 51.4L166.8 52.6L129.0 74.4L127.0 73.3z" fill="#c4dcf6" stroke="#6b7278" stroke-width="1.4" stroke-linejoin="round" /><path d="M209.7 96.8L167.8 121.0L167.8 95.7L209.7 71.5z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.4" stroke-linejoin="round" /><path d="M84.2 72.7L167.8 121.0L167.8 95.7L84.2 47.4z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.4" stroke-linejoin="round" /><path d="M204.7 100.9L168.8 121.6L168.8 120.4L208.7 97.4z" fill="#9cc3ee" stroke="#6b7278" stroke-width="1.4" stroke-linejoin="round" /><path d="M89.2 76.7L125.0 97.4L125.0 96.3L85.2 73.3z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.4" stroke-linejoin="round" /><path d="M131.0 100.9L166.8 121.6L166.8 120.4L127.0 97.4z" fill="#86b3e4" stroke="#6b7278" stroke-width="1.4" stroke-linejoin="round" /><path d="M126.0 23.3L209.7 71.5L167.8 95.7L84.2 47.4zM126.0 25.6L88.2 47.4L167.8 93.4L205.7 71.5z" fill="#c4dcf6" stroke="#6b7278" stroke-width="1.4" fill-rule="evenodd"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,77 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/param"
+@Screen(title: "Review a request or a suggestion", id: "DLG-LIB-04", device: .fit, chrome: "none")
+
+struct Entry: View {
+  var name: String
+  var from: String
+  var date: String
+  var on: Bool = false
+  var body: some View {
+    VStack(alignment: .leading, spacing: 1) { Text(name).bold(); Text("\(from) · \(date)").font(.caption).foregroundStyle(.secondary) }
+      .padding(7).frame(width: 220, alignment: .leading).border(on ? .blue : .separator, width: on ? 2 : 1)
+  }
+}
+struct Change: View {
+  var what: String
+  var old: String
+  var new: String
+  var body: some View { HStack(spacing: 8) { Text(what).frame(width: 110, alignment: .leading); Text(old).foregroundStyle(.secondary).frame(width: 70, alignment: .leading); Text(new).bold().frame(width: 90, alignment: .leading) } }
+}
+
+VStack(alignment: .leading, spacing: 14) {
+  Text("The admin of the space library: a part waiting for approval").foregroundStyle(.secondary)
+  DialogWindow(title: "Review a request or a suggestion", width: 860) {
+    HStack(alignment: .top, spacing: 18) {
+      VStack(alignment: .leading, spacing: 8) {
+        HStack(spacing: 8) { Text("Waiting for approval").bold(); Callout(1) }
+        VStack(alignment: .leading, spacing: 0) {
+          Entry(name: "Gridfinity bin", from: "Ana", date: "12 Dec", on: true)
+          Entry(name: "Battery box", from: "Print corner", date: "11 Dec")
+          Entry(name: "Shelf pin jig", from: "Wood shop", date: "9 Dec")
+        }
+        .background(.surface).id("E1")
+      }
+      VStack(alignment: .leading, spacing: 8) {
+        HStack(spacing: 8) { Text("Gridfinity bin").bold(); Callout(2) }
+        HStack(alignment: .top, spacing: 14) {
+          Image("DLG-LIB-04/bin.svg").resizable().frame(width: 280, height: 170).border(.separator)
+          VStack(alignment: .leading, spacing: 8) {
+            HStack(spacing: 8) { Label("Cells wide:").frame(width: 76); SpinBox(value: 2).frame(width: 80) }
+            HStack(spacing: 8) { Label("Cells deep:").frame(width: 76); SpinBox(value: 1).frame(width: 80) }
+            HStack(spacing: 8) { Label("Height units:").frame(width: 76); SpinBox(value: 3).frame(width: 80) }
+            HStack(spacing: 8) { Label("Dividers:").frame(width: 76); SpinBox(value: 1).frame(width: 80) }
+            HStack(spacing: 8) { Label("Magnets:").frame(width: 76); ComboBox(items: ["Yes", "No"], currentText: "Yes").frame(width: 80) }
+          }
+        }
+        .id("E2")
+        HStack(spacing: 8) { Text("What changed").bold(); Callout(3) }
+        VStack(alignment: .leading, spacing: 5) {
+          HStack(spacing: 8) { Text("").frame(width: 110); Text("Old").foregroundStyle(.secondary).frame(width: 70, alignment: .leading); Text("New").foregroundStyle(.secondary) }
+          Change(what: "Magnets", old: "locked", new: "can change")
+          Change(what: "wall", old: "1 mm", new: "1.2 mm")
+        }
+        .id("E3")
+      }
+    }
+    Divider()
+    HStack(spacing: 8) { HStack(spacing: 8) { Label("Reason:"); LineEdit("").frame(width: 360); PushButton("Return with reason").disabled(); PushButton("Approve", default: true) }.id("E4"); Callout(4) }
+  }
+  Text("The owner of a part: a suggestion").foregroundStyle(.secondary)
+  DialogWindow(title: "Review a request or a suggestion", width: 860) {
+    HStack(alignment: .top, spacing: 18) {
+      VStack(alignment: .leading, spacing: 8) {
+        Text("Suggestions").bold()
+        VStack(alignment: .leading, spacing: 0) { Entry(name: "Round base, 4 holes", from: "Wood shop", date: "13 Dec", on: true) }.background(.surface)
+      }
+      VStack(alignment: .leading, spacing: 8) {
+        Text("Round base, 4 holes").bold()
+        Image("SCR-LIB-01/round.svg").resizable().frame(width: 124, height: 80).border(.separator)
+      }
+    }
+    Divider()
+    HStack(spacing: 8) { HStack(spacing: 8) { Label("Reply:"); LineEdit("").frame(width: 360); PushButton("Close with reply"); PushButton("Take over", default: true) }.id("E5"); Callout(5) }
+  }
+}
+.padding(6)
```
