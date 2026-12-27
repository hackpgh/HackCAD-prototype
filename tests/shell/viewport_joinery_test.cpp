// The tool Joinery in the window (R-WOOD-005 to R-WOOD-007, SCR-WOOD-03): picking two parts, the kinds of joint and why one does not
// fit, the sizes, both parts changed as one step, every similar place at once, and which parts got longer.
#include "app_window.h"
#include "graphics.h"
#include "joinery_table.h"
#include "joint_mode.h"
#include "joint_panel.h"
#include "left_behind.h"
#include "longer_parts.h"
#include "place_beside.h"
#include "selection.h"
#include "theme.h"
#include "tool_register.h"
#include "value_field.h"
#include "viewport.h"
#include "viewport_fixture.h"
#include "waiting.h"

#include <QCheckBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSet>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>

#include <algorithm>

namespace {

using namespace Qt::StringLiterals;
using joinery_table::board;
using joinery_table::INCH;

struct Shop {
    QTemporaryDir folder;
    AppWindow app{{}, u"woodworking"_s};
    Project &project = app.project;
    StartWindow &window = app.window;

    Shop() { app.settings.setProfileFolder(folder.path()); }
    JointMode &mode() const { return *window.findChild<JointMode *>(); }
    JointPanel &panel() const { return mode().panel(); }
    LongerParts &longer() const { return *window.findChild<LongerParts *>(); }
    Viewport &view() const { return *window.findChild<Viewport *>(); }
    void select(const QStringList &bodies) const {
        QVERIFY(QTest::qWaitFor([&] { return std::ranges::all_of(bodies, [&](const auto &body) { return view().scene().find(body.toStdString()); }); }, 20000));
        std::vector<render::Item> items;
        for (const auto &body : bodies)
            items.push_back({.body = body.toStdString(), .kind = render::Kind::body, .number = 0});
        window.selection().set(items);
    }
    void start() const {
        window.tools().start(u"joinery"_s);
        settleLayout();
        QVERIFY(answered());
    }
    // A size, typed into its field and left with Tab.
    void type(const QString &key, const QString &text) const {
        auto *field = panel().field(key);
        QVERIFY(field);
        field->line()->setFocus();
        field->line()->selectAll();
        QTest::keyClicks(field->line(), text);
        QTest::keyClick(field->line(), Qt::Key_Tab);
    }
    bool isOn() const { return window.tools().active() == "joinery"_L1; }
    bool answered() const { return QTest::qWaitFor([this] { return mode().isCurrent(); }, 20000); }
    bool built() const { return QTest::qWaitFor([this] { return !isOn(); }, 20000) && project.waitForRebuild(); }
    QJsonArray joints() const { return QJsonDocument::fromJson(project.query(u"joints"_s).value_or(QByteArray())).object()["joints"_L1].toArray(); }
    void clickAt(double x, double y, double z) const {
        const auto at = view().camera().project({x * INCH, y * INCH, z * INCH}, {double(view().width()), double(view().height())}).at;
        QTest::mouseClick(&view(), Qt::LeftButton, {}, QPointF(at.x, at.y).toPoint());
    }
    // What the view gets from LongerParts, with the camera of the window.
    render::View drawn() const {
        render::View seen;
        seen.camera = view().camera();
        ViewColours colours;
        colours.accentFace = QColor(0, 0, 255);
        longer().draw(seen, colours);
        return seen;
    }
    // The line of E5 can be seen: in the properties, or at the bottom of the view while they are folded away.
    bool isTold() const { return line().isVisible() || drawn().labels.size() == std::size_t(longer().parts().size()) + 1; }
    const QLabel &line() const { return *app.find<QLabel>(u"SCR-WOOD-03.E5"_s); }
    // A side of 3/4 in, 11 in deep, and a shelf that meets its face in the middle.
    void shelf() const {
        QVERIFY(board(project, 1, u"Side"_s, {0, 0, 0}, {0.75, 11, 30}));
        QVERIFY(board(project, 2, u"Shelf"_s, {0.75, 0, 15}, {24, 11, 0.75}));
        QVERIFY(project.waitForRebuild());
    }
};

} // namespace

class ViewportJoineryTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void partsGotLonger();
    void theWordsStayInSight();
    void theNextActionEndsIt();
    void theSelectedPartsAreTheJoint();
    void twoClicksPickTheParts();
    void swapChangesTheSides();
    void aKindThatDoesNotFitSaysWhy();
    void partsApart();
    void aSizeThatIsTooLarge();
    void enterBeforeTheAnswer();
    void aJointOpenedAgain();
    void withTheKeysAlone();
};

VIEWPORT_INIT_TEST_CASE(ViewportJoineryTest)

// R-WOOD-007 TC-2: C1, C2; R-WOOD-006 C7; SCR-WOOD-03 E4, E5, A1.
void ViewportJoineryTest::partsGotLonger() {
    Shop shop;
    QVERIFY(joinery_table::frame(shop.project));
    shop.select({u"extrude-1"_s, u"extrude-5"_s});
    shop.start();
    shop.panel().picture(u"tenon"_s)->click();
    QVERIFY(shop.answered());
    QCOMPARE(shop.panel().kind(), u"tenon"_s);
    QVERIFY(!shop.panel().all().isHidden());
    QCOMPARE(shop.panel().all().text(), u"Apply to all 8 places like this"_s);
    QVERIFY(shop.panel().all().isChecked());
    emit shop.panel().accepted();
    QVERIFY(shop.built());
    QCOMPARE(shop.joints().size(), 8);
    QVERIFY(shop.isTold());
    QCOMPARE(shop.line().text(), u"✓ 8 joints · 4 parts got longer"_s);
    QCOMPARE(shop.mode().said(), u"8 joints · 4 parts got longer added"_s);
    QStringList bodies;
    for (const auto &part : shop.longer().parts()) {
        bodies << part.body;
        QCOMPARE(part.note, u"+1 in tenon, 2 ends"_s);
    }
    QCOMPARE(bodies, QStringList({u"extrude-5"_s, u"extrude-6"_s, u"extrude-7"_s, u"extrude-8"_s}));
    // They are painted in the view, each with its words.
    shop.view().zoomToFit();
    QVERIFY(QTest::qWaitFor([&] { return !shop.view().isMoving(); }));
    const auto seen = shop.drawn();
    QCOMPARE(seen.colours.size(), std::size_t(4));
    QCOMPARE(seen.labels.size(), shop.line().isVisible() ? std::size_t(4) : std::size_t(5));

    QTest::mouseClick(&shop.view(), Qt::LeftButton, {}, QPoint(4, shop.view().height() / 2)); // an empty place
    QVERIFY(!shop.line().isVisible());
    QVERIFY(shop.longer().parts().isEmpty());
    QVERIFY(shop.drawn().colours.empty());
    QVERIFY(shop.drawn().labels.empty());

    // One undo takes all of them back.
    shop.project.undo();
    QVERIFY(shop.project.waitForRebuild());
    QCOMPARE(shop.joints().size(), 0);
}

// E2, E5: what lies over the view covers none of the words on the parts, wherever it is.
void ViewportJoineryTest::theWordsStayInSight() {
    Shop shop;
    QVERIFY(joinery_table::frame(shop.project));
    shop.select({u"extrude-1"_s, u"extrude-5"_s});
    shop.start();
    QWidget cover(&shop.view()); // as a card over the view
    const auto coverAt = [&](const render::Vec3 &point) {
        const auto at = shop.view().camera().project(point, {double(shop.view().width()), double(shop.view().height())}).at;
        cover.setGeometry(QRect(QPointF(at.x, at.y).toPoint() - QPoint(60, 40), QSize(120, 80)));
        cover.show();
    };
    const auto covered = [&](const render::View &seen) {
        int count = 0;
        const auto over = lyingOver(shop.view(), shop.view().devicePixelRatio());
        for (const auto &label : seen.labels)
            for (const auto &one : over)
                count += one.intersects(QRect(int(label.at.x), int(label.at.y), label.image->width, label.image->height)) ? 1 : 0;
        return count;
    };
    shop.view().zoomToFit();
    QVERIFY(QTest::qWaitFor([&] { return !shop.view().isMoving(); }));
    render::View asked;
    asked.camera = shop.view().camera();
    shop.mode().draw(asked, {});
    QVERIFY(!asked.labels.empty());
    const auto ratio = shop.view().devicePixelRatio();
    cover.setGeometry(int(asked.labels[0].at.x / ratio), int(asked.labels[0].at.y / ratio), 120, 60);
    cover.show();
    QVERIFY(lyingOver(shop.view(), 1).contains(cover.geometry()));
    QCOMPARE(covered(asked), int(asked.labels.size())); // the cover is on them
    render::View kept;
    kept.camera = shop.view().camera();
    shop.mode().draw(kept, {});
    QCOMPARE(kept.labels.size(), asked.labels.size());
    QCOMPARE(covered(kept), 0);
    cover.hide();

    emit shop.panel().accepted();
    QVERIFY(shop.built());
    QCOMPARE(shop.longer().parts().size(), 4);
    for (const auto &part : shop.longer().parts()) {
        const auto *shape = shop.view().scene().find(part.body.toStdString());
        QVERIFY(shape);
        coverAt((shape->bounds.low + shape->bounds.high) * 0.5);
        const auto seen = shop.drawn();
        QVERIFY(seen.labels.size() >= std::size_t(4));
        QCOMPARE(covered(seen), 0);
    }
}

// R-WOOD-007 C2: another tool or a change ends it as well.
void ViewportJoineryTest::theNextActionEndsIt() {
    Shop shop;
    shop.shelf();
    shop.select({u"extrude-1"_s, u"extrude-2"_s});
    shop.start();
    emit shop.panel().accepted();
    QVERIFY(shop.built());
    QCOMPARE(shop.line().text(), u"✓ 1 joint · 1 part got longer"_s);
    QTest::qWait(50);
    QVERIFY(shop.isTold()); // it does not go by itself
    shop.window.tools().start(u"measure"_s);
    QVERIFY(!shop.line().isVisible());
    QVERIFY(shop.longer().words().isEmpty());
}

// SCR-WOOD-03 I1, E1, E2, E3.
void ViewportJoineryTest::theSelectedPartsAreTheJoint() {
    Shop shop;
    shop.shelf();
    shop.select({u"extrude-2"_s, u"extrude-1"_s});
    shop.start();
    QCOMPARE(shop.panel().kind(), u"dado"_s);
    QCOMPARE(shop.panel().who(), u"Side gets the groove · Shelf goes in"_s);
    QVERIFY(shop.panel().isAcceptable());
    QVERIFY(shop.panel().all().isHidden()); // there is no other place
    shop.view().zoomToFit();
    QVERIFY(QTest::qWaitFor([&] { return !shop.view().isMoving(); }));
    render::View seen;
    seen.camera = shop.view().camera();
    shop.mode().draw(seen, {});
    QVERIFY(seen.layers.size() >= 3); // the outlines, what is cut and what is gained
    QCOMPARE(seen.labels.size(), std::size_t(1)); // the depth of the groove
    emit shop.panel().accepted();
    QVERIFY(shop.built());
    const auto joint = shop.joints()[0].toObject();
    QCOMPARE(joint["first"_L1].toString(), u"extrude-1"_s);
    QCOMPARE(joint["second"_L1].toString(), u"extrude-2"_s);
}

// S1 and the picks in the view.
void ViewportJoineryTest::twoClicksPickTheParts() {
    Shop shop;
    shop.shelf();
    shop.start();
    QVERIFY(!shop.panel().isAcceptable());
    QCOMPARE(shop.panel().who(), u"Pick two parts that meet"_s);
    QCOMPARE(shop.mode().hint(), u"Pick two parts that meet"_s);
    shop.view().zoomToFit();
    QVERIFY(QTest::qWaitFor([&] { return !shop.view().isMoving(); }));
    shop.clickAt(12, 4, 15.75);
    QCOMPARE(shop.mode().picked(), QStringList{u"extrude-2"_s});
    shop.clickAt(0.375, 0, 5);
    QCOMPARE(shop.mode().picked(), QStringList({u"extrude-2"_s, u"extrude-1"_s}));
    QVERIFY(shop.answered());
    QVERIFY(shop.panel().isAcceptable());
}

// I3.
void ViewportJoineryTest::swapChangesTheSides() {
    Shop shop; // end to end: either can be the first
    QVERIFY(board(shop.project, 1, u"Left"_s, {0, 0, 0}, {10, 4, 0.75}));
    QVERIFY(board(shop.project, 2, u"Right"_s, {10, 0, 0}, {10, 4, 0.75}));
    QVERIFY(shop.project.waitForRebuild());
    shop.select({u"extrude-1"_s, u"extrude-2"_s});
    shop.start();
    const auto before = shop.mode().answer();
    QVERIFY(before["swap"_L1].toString().isEmpty()); // the reason why not
    QVERIFY(shop.panel().swapButton().isEnabled());
    shop.panel().swapButton().click();
    QVERIFY(shop.answered());
    QCOMPARE(shop.mode().answer()["first"_L1].toString(), before["second"_L1].toString());
    QCOMPARE(shop.mode().answer()["second"_L1].toString(), before["first"_L1].toString());
}

// S2.
void ViewportJoineryTest::aKindThatDoesNotFitSaysWhy() {
    Shop shop;
    shop.shelf();
    shop.select({u"extrude-1"_s, u"extrude-2"_s});
    shop.start();
    int refused = 0;
    for (const auto &kind : shop.mode().answer()["kinds"_L1].toArray()) {
        auto *picture = shop.panel().picture(kind["kind"_L1].toString());
        QVERIFY(picture);
        QVERIFY(!picture->accessibleName().isEmpty());
        const auto reason = kind["reason"_L1].toString();
        QCOMPARE(picture->isEnabled(), reason.isEmpty());
        if (!reason.isEmpty()) {
            ++refused;
            QVERIFY(picture->toolTip().contains(reason));
        }
    }
    QVERIFY(refused > 0); // a box joint needs a corner
}

// S3 and R-WOOD-005 C7.
void ViewportJoineryTest::partsApart() {
    Shop shop;
    QVERIFY(board(shop.project, 1, u"Side"_s, {0, 0, 0}, {0.75, 11, 30}));
    QVERIFY(board(shop.project, 2, u"Shelf"_s, {1, 0, 15}, {24, 11, 0.75}));
    QVERIFY(shop.project.waitForRebuild());
    shop.select({u"extrude-1"_s, u"extrude-2"_s});
    shop.start();
    QVERIFY(!shop.panel().isAcceptable());
    QVERIFY(!shop.panel().problem().isEmpty());
    emit shop.panel().accepted();
    QVERIFY(shop.isOn());
    QCOMPARE(shop.joints().size(), 0);
}

// R-WOOD-005 C7: the reason stands in the panel, and a smaller size takes it away.
void ViewportJoineryTest::aSizeThatIsTooLarge() {
    Shop shop;
    shop.shelf();
    shop.select({u"extrude-1"_s, u"extrude-2"_s});
    shop.start();
    shop.type(u"depth"_s, u"0.72"_s);
    QVERIFY(shop.answered());
    QVERIFY(!shop.panel().isAcceptable());
    QVERIFY(!shop.panel().problem().isEmpty());
    shop.type(u"depth"_s, u"3/8"_s);
    QVERIFY(shop.answered());
    QVERIFY(shop.panel().isAcceptable());
    QVERIFY(shop.panel().problem().isEmpty());
    emit shop.panel().accepted();
    QVERIFY(shop.built());
    QCOMPARE(shop.joints()[0]["longer"_L1]["mm"_L1].toDouble(), 0.375 * INCH);
}

void ViewportJoineryTest::enterBeforeTheAnswer() {
    Shop shop;
    shop.shelf();
    shop.select({u"extrude-1"_s, u"extrude-2"_s});
    shop.window.tools().start(u"joinery"_s);
    emit shop.panel().accepted(); // the answer is still on its way
    QVERIFY(shop.built());
    QCOMPARE(shop.joints().size(), 1);
}

// R-HIST-013: the same panel with the settings of the joint; the change is one step.
void ViewportJoineryTest::aJointOpenedAgain() {
    Shop shop;
    shop.shelf();
    shop.select({u"extrude-1"_s, u"extrude-2"_s});
    shop.start();
    emit shop.panel().accepted();
    QVERIFY(shop.built());
    const auto step = shop.joints()[0]["feature"_L1].toString();
    QVERIFY(shop.mode().editStep(step, u"joint"_s, u"joinery"_s));
    QVERIFY(shop.answered());
    QCOMPARE(shop.panel().kind(), u"dado"_s);
    QCOMPARE(shop.panel().who(), u"Side gets the groove · Shelf goes in"_s);
    shop.type(u"depth"_s, u"3/8"_s);
    QVERIFY(shop.answered());
    emit shop.panel().accepted();
    QVERIFY(shop.built());
    QCOMPARE(shop.joints().size(), 1);
    QCOMPARE(shop.joints()[0]["longer"_L1]["mm"_L1].toDouble(), 0.375 * INCH);
}

void ViewportJoineryTest::withTheKeysAlone() {
    Shop shop;
    shop.shelf();
    shop.select({u"extrude-1"_s, u"extrude-2"_s});
    shop.start();
    // Tab goes through the panel: the kinds, the parts, the sizes and what ends it.
    shop.panel().picture(u"dado"_s)->setFocus();
    QSet<QWidget *> reached;
    for (auto *at = shop.window.focusWidget(); at && !reached.contains(at) && reached.size() < 60; at = shop.window.focusWidget()) {
        reached << at;
        QTest::keyClick(at, Qt::Key_Tab);
    }
    for (auto *at : {static_cast<QWidget *>(shop.panel().field(u"depth"_s)->line()), static_cast<QWidget *>(shop.panel().field(u"gap"_s)->line())})
        QVERIFY(reached.contains(at));
    // Space chooses a kind, Enter in a size makes the joint.
    shop.panel().picture(u"pocket"_s)->setFocus();
    QTest::keyClick(shop.panel().picture(u"pocket"_s), Qt::Key_Space);
    QVERIFY(shop.answered());
    QCOMPARE(shop.panel().kind(), u"pocket"_s);
    QTest::keyClick(shop.panel().field(u"screw"_s)->line(), Qt::Key_Return);
    QVERIFY(shop.built());
    QCOMPARE(shop.joints().size(), 1);
    QCOMPARE(shop.joints()[0]["kind"_L1].toString(), u"pocket"_s);
    // Esc leaves the tool and nothing else.
    shop.project.undo();
    QVERIFY(shop.project.waitForRebuild());
    shop.select({u"extrude-1"_s, u"extrude-2"_s});
    shop.start();
    QTest::keyClick(&shop.view(), Qt::Key_Return); // Enter in the view makes it too
    QVERIFY(shop.built());
    QCOMPARE(shop.joints().size(), 1);
    shop.project.undo();
    QVERIFY(shop.project.waitForRebuild());
    shop.select({u"extrude-1"_s, u"extrude-2"_s});
    shop.start();
    QVERIFY(windowHasKeys(shop.window));
    shop.view().setFocus();
    QTest::keyClick(&shop.view(), Qt::Key_Escape);
    if (shop.isOn()) // in a narrow window the first one closes the properties over the view
        QTest::keyClick(&shop.view(), Qt::Key_Escape);
    QTRY_VERIFY(!shop.isOn());
    QCOMPARE(shop.joints().size(), 0);
}

QTEST_MAIN(ViewportJoineryTest)
#include "viewport_joinery_test.moc"
