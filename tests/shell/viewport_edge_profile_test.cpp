// The Edge profile tool in the window: R-FEAT-026 C1 to C5, SCR-MODEL-12 E1 to E6, S1 to S3, I1, I2, A1.
#include "viewport_fixture.h"

#include "edge_profile_mode.h"
#include "edge_profile_panel.h"
#include "preview_ghost.h"
#include "tool_register.h"
#include "value_field.h"

#include <QAbstractButton>
#include <QComboBox>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QLabel>
#include <QPushButton>

using namespace Qt::StringLiterals;

class ViewportEdgeProfileTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void cutsAGrooveRoundTwoEdges();
    void anOpenProfileIsRed();
    void aCornerTooTightIsRed();
};

VIEWPORT_INIT_TEST_CASE(ViewportEdgeProfileTest)

namespace {

bool answered(const PreviewGhost &ghost) { return ghost.isCurrent() && (ghost.body() || ghost.isFailed()); }

bool ready(const PreviewGhost &ghost, int within = 20000) {
    QElapsedTimer clock;
    clock.start();
    while (!answered(ghost) && clock.elapsed() < within)
        QTest::qWait(5);
    return answered(ghost);
}

// The top edges of the block 40 x 20 x 10 in the origin.
const Vec3 FRONT{20, 0, 10}, RIGHT{40, 10, 10};

// What the tool is tried on: the block with a closed or an open profile, or a round post with a profile too wide for it.
enum class On { closed, open, post };

// A profile `wide` mm across and 2 mm high on the front plane, closed unless `open`.
QByteArray profile(bool open, double wide = 2) {
    const auto x = QByteArray::number(wide);
    QByteArray entities = R"({"id":"line-1","kind":"line","start":[0,0],"end":[)" + x + R"(,0]},)"
                          R"({"id":"line-2","kind":"line","start":[)" + x + R"(,0],"end":[)" + x + R"(,2]},)"
                          R"({"id":"line-3","kind":"line","start":[)" + x + R"(,2],"end":[0,2]})";
    if (!open)
        entities += R"(,{"id":"line-4","kind":"line","start":[0,2],"end":[0,0]})";
    QByteArray joins = R"({"id":"j-1","type":"coincident","refs":[{"entity":"line-1","at":"end"},{"entity":"line-2","at":"start"}]},)"
                       R"({"id":"j-2","type":"coincident","refs":[{"entity":"line-2","at":"end"},{"entity":"line-3","at":"start"}]})";
    if (!open)
        joins += R"(,{"id":"j-3","type":"coincident","refs":[{"entity":"line-3","at":"end"},{"entity":"line-4","at":"start"}]},)"
                 R"({"id":"j-4","type":"coincident","refs":[{"entity":"line-4","at":"end"},{"entity":"line-1","at":"start"}]})";
    return R"({"part":"part-1","attachment":{"plane":"front","offset":0},"entities":[)" + entities + R"(],"constraints":[)" + joins + "]}";
}

// The block (or a post 3 mm round and 10 high in the origin) with a profile sketch, seen from the front right above, with Edge profile on
// (I1). The profile is sketch-1 on the block, sketch-2 on the post.
struct Tool : Opened {
    explicit Tool(On on = On::closed) : Opened(on == On::post ? QByteArray() : QByteArray(R"("width":40,"depth":20,"distance":10)")) {
        if (!QTest::qWaitForWindowActive(&window))
            qWarning("the window did not become active");
        if (on == On::post &&
            (!runCommand(project, "create_part", R"({"name":"Post"})") ||
             !runCommand(project, "add_sketch", R"({"part":"part-1","entities":[{"id":"circle-1","kind":"circle","center":[0,0],"radius":3}],)"
                                                R"("constraints":[]})") ||
             !runCommand(project, "add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["circle-1"],"distance":10})")))
            qWarning("the post was not made");
        if (!runCommand(project, "add_sketch", profile(on == On::open, on == On::post ? 5 : 2)))
            qWarning("the profile sketch was not added");
        QVERIFY(project.waitForRebuild());
        if (on == On::post)
            look(StandardView::isometric, {0, 0, 5}, 30, false);
        else
            look(StandardView::isometric, {20, 10, 5}, 70, false);
        window.tools().start(u"edge_profile"_s);
        QApplication::processEvents();
    }
    EdgeProfileMode &mode() { return *window.findChild<EdgeProfileMode *>(); }
    EdgeProfilePanel &panel() { return mode().panel(); }
    const PreviewGhost &ghost() { return *mode().findChild<PreviewGhost *>(); }
    template <typename Widget> Widget &part(const char *clause) {
        auto *row = panel().findChild<QWidget *>(QLatin1StringView(clause));
        if (!row)
            qFatal("no part %s", clause);
        return *row->findChild<Widget *>();
    }
    void clickAt(const Vec3 &point) {
        click(seen(point));
        QApplication::processEvents();
    }
    void choose(const QString &sketch) {
        auto &box = panel().profileBox();
        box.setCurrentIndex(box.findData(sketch));
        QApplication::processEvents();
    }
    bool hasStep(const QString &id) {
        for (const auto &part : project.parts())
            for (const auto &feature : part.features)
                if (feature.id == id)
                    return true;
        return false;
    }
    QPushButton &button(const QString &name) {
        auto *found = panel().findChild<QPushButton *>(name);
        if (!found)
            qFatal("no button %s", qPrintable(name));
        return *found;
    }
};

} // namespace

// S1, E1 to E6, I2, A1, C1, C2: the sketch and two edges give a ghost; Cut, no fit, not turned and no inset are what a new step has.
void ViewportEdgeProfileTest::cutsAGrooveRoundTwoEdges() {
    Tool on;
    QVERIFY(on.mode().isOn());
    QCOMPARE(*on.mode().hint(), u"Pick a profile sketch, or sketch a new one"_s); // S1
    QVERIFY(on.panel().operationButton(u"cut"_s).isChecked());                    // E3
    QCOMPARE(on.panel().fit(), u"none"_s);                                        // E4
    QVERIFY(!on.panel().isUpsideDown() && !on.panel().isOtherSide());             // E5
    QCOMPARE(on.panel().insetField().formula(), u"0"_s);                          // E6
    QVERIFY(!on.panel().operationButton(u"join"_s).text().isEmpty());             // A1: named as well as drawn

    QCOMPARE(on.panel().profileBox().placeholderText(), u"Pick a sketch"_s); // E1, while none is chosen
    on.choose(u"sketch-1"_s);
    QCOMPARE(on.panel().sketch(), u"sketch-1"_s);
    QCOMPARE(on.part<QLabel>("SCR-MODEL-12.E2").text(), u"Click the edges to run along"_s);
    on.clickAt(FRONT);
    QCOMPARE(on.panel().edges().size(), 1);
    QCOMPARE(on.panel().edgeText(), u"1 edge"_s);
    QVERIFY(ready(on.ghost())); // I2: the ghost comes with the first edge
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
    on.clickAt(RIGHT);
    QCOMPARE(on.panel().edgeText(), u"2 edges"_s);
    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));

    on.clickAt(RIGHT); // a picked edge goes out again
    QCOMPARE(on.panel().edges().size(), 1);
    on.clickAt(RIGHT);
    QCOMPARE(on.panel().edges().size(), 2);

    on.panel().upsideDownButton().click();
    QVERIFY(on.panel().isUpsideDown());
    on.panel().fitBox().setCurrentIndex(on.panel().fitBox().findData(u"slip"_s));
    QCOMPARE(on.panel().fit(), u"slip"_s);
    QCOMPARE(on.panel().fitBox().currentText(), u"Slip · Slides in by hand"_s);
    const auto arguments = on.panel().arguments();
    QCOMPARE(arguments[u"operation"_s].toString(), u"cut"_s);
    QCOMPARE(arguments[u"fit"_s].toString(), u"slip"_s);
    QVERIFY(arguments[u"upsideDown"_s].toBool());
    QCOMPARE(arguments[u"edges"_s].toArray().size(), 2);
    QVERIFY(ready(on.ghost()));
    QVERIFY2(!on.ghost().isFailed(), qPrintable(on.ghost().reason()));
    QVERIFY(on.panel().isAcceptable());

    on.button(u"edgeProfileOk"_s).click();
    QVERIFY(on.project.waitForRebuild());
    QApplication::processEvents();
    QVERIFY(on.hasStep(u"edge_profile-1"_s));
    QVERIFY(!on.mode().isOn());
}

// S2: an open profile turns the ghost red with the reason, OK is off, and Cancel leaves the project as it was.
void ViewportEdgeProfileTest::anOpenProfileIsRed() {
    Tool on(On::open);
    on.choose(u"sketch-1"_s);
    on.clickAt(FRONT);
    QCOMPARE(on.panel().edges().size(), 1);
    QVERIFY(ready(on.ghost()));
    QVERIFY(on.ghost().isFailed());
    QVERIFY2(on.ghost().reason().contains(u"This profile is open: close it or use Sweep"_s), qPrintable(on.ghost().reason()));
    QVERIFY(!on.panel().isAcceptable());

    on.panel().operationButton(u"join"_s).click();
    QCOMPARE(on.panel().operation(), u"join"_s);
    on.button(u"edgeProfileCancel"_s).click();
    QApplication::processEvents();
    QVERIFY(!on.mode().isOn());
    QVERIFY(!on.hasStep(u"edge_profile-1"_s));
}

// S3, R-FEAT-026 C6: a profile 5 mm wide round a post 3 mm round turns the ghost red, names the edge and draws it red; OK is off.
void ViewportEdgeProfileTest::aCornerTooTightIsRed() {
    Tool on(On::post);
    on.choose(u"sketch-2"_s);
    on.clickAt({0, -3, 10});
    QCOMPARE(on.panel().edges().size(), 1);
    QVERIFY(ready(on.ghost()));
    QVERIFY(on.ghost().isFailed());
    QVERIFY(on.ghost().failedElement() > 0); // the corner, drawn red
    QVERIFY2(on.panel().problem().startsWith(u"Profile too wide for this corner: "_s), qPrintable(on.panel().problem()));
    QVERIFY(!on.panel().isAcceptable());
}

QTEST_MAIN(ViewportEdgeProfileTest)
#include "viewport_edge_profile_test.moc"
