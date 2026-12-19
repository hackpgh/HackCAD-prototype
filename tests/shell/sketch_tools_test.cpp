// The tools that turn a sketch into a part take a finished sketch that is selected (#249: R-TYPE-017 C3, R-SKT-047 C1, R-FEAT-002 C1).
#include "app_window.h"
#include "extrude_mode.h"
#include "model.h"
#include "start_window.h"
#include "theme.h"

#include <QAction>
#include <QtTest>

namespace {

using Qt::StringLiterals::operator""_s;

// A plate of 100 x 60 mm with four holes, on the Top plane, as in the developer's picture.
const QByteArray PLATE = R"("constraints":[],"entities":[
    {"id":"line-1","kind":"line","start":[0,0],"end":[100,0]},{"id":"line-2","kind":"line","start":[100,0],"end":[100,60]},
    {"id":"line-3","kind":"line","start":[100,60],"end":[0,60]},{"id":"line-4","kind":"line","start":[0,60],"end":[0,0]},
    {"id":"circle-1","kind":"circle","center":[20,30],"radius":6},{"id":"circle-2","kind":"circle","center":[80,30],"radius":6},
    {"id":"circle-3","kind":"circle","center":[50,45],"radius":5},{"id":"circle-4","kind":"circle","center":[50,15],"radius":9}]})";

// The app with a new project of one type that has only that sketch.
struct App : AppWindow {
    QString sketch;
    explicit App(const QString &type) : AppWindow({}, type) {
        [&] {
            QVERIFY(runCommand(project, "create_part", R"({"name":"Plate"})"));
            const auto part = project.parts().back().id.toUtf8();
            QVERIFY2(runCommand(project, "add_sketch", R"({"part":")" + part + "\"," + PLATE), qPrintable(project.problem()));
        }();
        sketch = project.parts().back().features.back().id;
        QApplication::processEvents();
    }
    ToolRegister &tools = window.tools();
    ExtrudeMode &extrude() { return *window.findChild<ExtrudeMode *>(); }
};

} // namespace

class SketchToolsTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { useTheme(Theme::Light); }
    void aSelectedSketchCanBeMadeAPart();
};

void SketchToolsTest::aSelectedSketchCanBeMadeAPart() {
    for (const auto &type : {u"woodworking"_s, u"print3d"_s, u"electronics"_s, u"machining"_s}) {
        App app(type);
        QVERIFY(!app.sketch.isEmpty());
        app.window.selection().set({{app.sketch.toStdString(), render::Kind::body, 0}});
        QApplication::processEvents();
        const auto usable = app.tools.usableTools({});
        for (const auto &tool : {u"extrude"_s, u"revolve"_s, u"sweep"_s, u"loft"_s}) {
            QVERIFY2(app.tools.action(tool)->isEnabled(), qPrintable(type + u' ' + tool + u": "_s + app.tools.whyNot(tool)));
            QVERIFY2(usable.contains(tool), qPrintable(type + u' ' + tool));
        }
        QCOMPARE(app.tools.action(u"extrude"_s)->iconText(), u"Extrude"_s); // not Push-pull

        // Extrude starts on the plate with its four holes: the region of the outline, not the discs inside the holes.
        app.tools.action(u"extrude"_s)->trigger();
        QApplication::processEvents();
        QVERIFY(app.extrude().isOn());
        QCOMPARE(app.extrude().sketch(), app.sketch);
        QCOMPARE(app.extrude().regions().size(), qsizetype(1));
        app.tools.action(u"extrude"_s)->trigger(); // ends it
        QApplication::processEvents();
    }
}

QTEST_MAIN(SketchToolsTest)
#include "sketch_tools_test.moc"
