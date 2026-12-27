// Project ▸ From part: the named features of a part, ticked into the open sketch by name (R-SKT-037 TC-1 and TC-4, DLG-SKETCH-04).
#include "drawn_fixture.h"
#include "interface_scale.h"
#include "named_features_card.h"
#include "sketch_from_part.h"
#include "theme.h"
#include "tool_button.h"

#include <QCheckBox>
#include <QComboBox>
#include <QEnterEvent>
#include <QLabel>
#include <QLayout>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>

#include <algorithm>
#include <cmath>

namespace {

// Seen from above, on the Top plane, as the sketch is:
// - X beam, 80 x 20 x 10 from (0, 30), with four end holes of 5 cut through it, named "End holes";
// - Rail, 80 x 20 x 10 from (0, -40), with two slots 60 x 2 cut through it, "Outer V-slot, left" and "Outer V-slot, right";
// - Lead screw nut, 30 x 20 x 10 from (100, 0), with four mounting holes of 3, "Mounting holes";
// - Plate, 50 x 40 x 5 from (150, 0), with eleven holes "Hole A" to "Hole K" and a slot "Guide slot" from (160, 18) to (190, 22), each
//   cut on its own, under Cover, 50 x 40 x 5 on top of it;
// - Box, 20 x 20 x 10 from (220, 0), with no name of its own.
struct FromPart : Drawn {
    FromPart() : Drawn({1440, 900}) {
        part("X beam");
        block("part-2", 0, 30, 80, 50, 10);
        const auto ends = sketchOf("part-2", circles({{5, 35}, {5, 45}, {75, 35}, {75, 45}}, 2.5));
        rename(cut("part-2", ends, regionsOf(ends)), "End holes");
        part("Rail");
        block("part-3", 0, -40, 80, -20, 10);
        const auto pockets = sketchOf("part-3", rectangle(10, -38, 70, -36, 1) + "," + rectangle(10, -24, 70, -22, 5));
        const auto both = regionsOf(pockets);
        rename(cut("part-3", pockets, {both[0]}), "Outer V-slot, left");
        rename(cut("part-3", pockets, {both[1]}), "Outer V-slot, right");
        part("Lead screw nut");
        block("part-4", 100, 0, 130, 20, 10);
        const auto nut = sketchOf("part-4", circles({{105, 5}, {125, 5}, {105, 15}, {125, 15}}, 1.5));
        rename(cut("part-4", nut, regionsOf(nut)), "Mounting holes");
        part("Plate");
        block("part-5", 150, 0, 200, 40, 5);
        QList<QPair<double, double>> places;
        for (int i = 0; i < 11; ++i)
            places << QPair<double, double>(155 + 4 * i, i % 2 ? 8 : 32);
        const auto holes = sketchOf("part-5", circles(places, 1) + "," + rectangle(160, 18, 190, 22, 50));
        const auto regions = regionsOf(holes);
        char letter = 'A';
        for (const auto &region : regions)
            rename(cut("part-5", holes, {region}), region.contains(u"line"_s) ? u"Guide slot"_s : u"Hole "_s + QLatin1Char(letter++));
        part("Cover");
        block("part-6", 150, 0, 200, 40, 5, 5);
        part("Box");
        block("part-7", 220, 0, 240, 20, 10);
        view.setCamera({{120, 5, 0}, 0, 90, 140, false});
    }

    void part(const char *name) { QVERIFY(runCommand(project, "create_part", R"({"name":")" + QByteArray(name) + "\"}")); }
    static QByteArray number(double value) { return QByteArray::number(value, 'g', 17); }
    static QByteArray pair(double x, double y) { return "[" + number(x) + "," + number(y) + "]"; }
    // The lines of a rectangle, numbered from `first`.
    static QByteArray rectangle(double x0, double y0, double x1, double y1, int first) {
        const QByteArray corners[] = {pair(x0, y0), pair(x1, y0), pair(x1, y1), pair(x0, y1)};
        QByteArray all;
        for (int i = 0; i < 4; ++i)
            all += QByteArray(i ? "," : "") + R"({"id":"line-)" + QByteArray::number(first + i) + R"(","kind":"line","start":)" + corners[i] + R"(,"end":)" +
                   corners[(i + 1) % 4] + "}";
        return all;
    }
    static QByteArray circles(const QList<QPair<double, double>> &centres, double radius) {
        QByteArray all;
        for (qsizetype i = 0; i < centres.size(); ++i)
            all += QByteArray(i ? "," : "") + R"({"id":"circle-)" + QByteArray::number(i + 1) + R"(","kind":"circle","center":)" +
                   pair(centres[i].first, centres[i].second) + R"(,"radius":)" + number(radius) + "}";
        return all;
    }
    QString sketchOf(const char *part, const QByteArray &entities) {
        [&] { QVERIFY2(runCommand(project, "add_sketch", R"({"part":")" + QByteArray(part) + R"(","entities":[)" + entities + R"(],"constraints":[]})"),
                       qPrintable(project.problem())); }();
        return u"sketch-"_s + QString::number(++m_sketches);
    }
    QStringList regionsOf(const QString &sketch) {
        QStringList names;
        const auto text = project.query(u"sketch"_s, R"({"sketch":")" + sketch.toUtf8() + "\"}");
        for (const auto &region : QJsonDocument::fromJson(text.value_or(QByteArray())).object()["regions"_L1].toArray())
            names << region["name"_L1].toString();
        return names;
    }
    QString extrude(const char *part, const QString &sketch, const QStringList &regions, double distance, const QByteArray &more) {
        QByteArray names;
        for (const auto &name : regions)
            names += (names.isEmpty() ? "\"" : ",\"") + name.toUtf8() + "\"";
        [&] { QVERIFY2(runCommand(project, "add_extrude", R"({"part":")" + QByteArray(part) + R"(","sketch":")" + sketch.toUtf8() +
                                                              R"(","regions":[)" + names + "],\"distance\":" + number(distance) + more + "}"),
                       qPrintable(project.problem())); }();
        return u"extrude-"_s + QString::number(++m_extrudes);
    }
    QString block(const char *part, double x0, double y0, double x1, double y1, double height, double offset = 0) {
        const auto sketch = sketchOf(part, rectangle(x0, y0, x1, y1, 1));
        return extrude(part, sketch, regionsOf(sketch), height, offset ? ",\"offset\":" + number(offset) : QByteArray());
    }
    QString cut(const char *part, const QString &sketch, const QStringList &regions) {
        return extrude(part, sketch, regions, 10, R"(,"operation":"cut")");
    }
    void rename(const QString &feature, const QString &name) {
        QVERIFY(runCommand(project, "rename_feature", R"({"feature":")" + feature.toUtf8() + R"(","name":")" + name.toUtf8() + "\"}"));
    }

    SketchFromPart &fromPart() { return *window.findChild<SketchFromPart *>(); }
    NamedFeaturesCard &card() { return fromPart().card(); }
    QComboBox &parts() { return *card().findChild<QComboBox *>(u"DLG-SKETCH-04.E1"_s); }
    QLineEdit &search() { return *card().findChild<QLineEdit *>(u"DLG-SKETCH-04.E3"_s); }
    QLabel &empty() { return *card().findChild<QLabel *>(u"namedFeaturesEmpty"_s); }
    void start() { bar().findChild<QAction *>(u"project-from-part"_s)->trigger(); }
    QStringList rows() {
        QStringList names;
        for (const auto *box : card().rows())
            names << box->text() + (box->isChecked() ? u" ✓"_s : QString());
        return names;
    }
    QCheckBox *row(const QString &label) {
        const auto all = card().rows();
        const auto found = std::find_if(all.begin(), all.end(), [&](const QCheckBox *box) { return box->text() == label; });
        return found == all.end() ? nullptr : *found;
    }
    // A click on a row, as the pointer gives it, and the rebuild that follows.
    void tick(const QString &label) {
        auto *box = row(label);
        QVERIFY2(box, qPrintable(label));
        QTest::mouseClick(box, Qt::LeftButton, {}, QPoint(box->height() / 2, box->height() / 2));
        QVERIFY(rebuilt(project));
    }
    void choose(const QString &name) {
        const int i = parts().findText(name);
        QVERIFY2(i >= 0, qPrintable(name));
        parts().setCurrentIndex(i);
        emit parts().activated(i);
    }
    // Where projected shapes of one kind are: the centres of circles, or the ends of lines, rounded to 1e-6.
    QList<Vec2> where(const QString &kind) {
        QList<Vec2> found;
        for (const auto &shape : shapes(kind))
            if (kind == u"circle")
                found << point(shape["center"_L1]);
            else
                found << point(shape["start"_L1]) << point(shape["end"_L1]);
        return found;
    }
    static bool closeTo(const QList<Vec2> &found, const QList<Vec2> &wanted) {
        return found.size() == wanted.size() && std::all_of(wanted.begin(), wanted.end(), [&](const Vec2 &one) {
                   return std::any_of(found.begin(), found.end(), [&](const Vec2 &other) { return apart(one, other) < 1e-6; });
               });
    }
    // How many pixels of the picture, in a square of so many pixels around a point, have the colour of the outline.
    int outlined(const QPointF &centre, int half) {
        const auto picture = view.offScreen();
        const auto accent = viewColours(view.palette()).accent;
        const double ratio = picture.width() / double(view.width());
        int count = 0;
        for (int y = int((centre.y() - half) * ratio); y <= int((centre.y() + half) * ratio); ++y)
            for (int x = int((centre.x() - half) * ratio); x <= int((centre.x() + half) * ratio); ++x) {
                const QColor pixel = picture.pixelColor(x, y);
                count += std::abs(pixel.red() - accent.red()) + std::abs(pixel.green() - accent.green()) + std::abs(pixel.blue() - accent.blue()) < 40;
            }
        return count;
    }

    int m_sketches = 1, m_extrudes = 0;
};

// The widths that a widget takes, one after the other.
struct Widths : QObject {
    explicit Widths(QWidget &widget) { widget.installEventFilter(this); }
    bool eventFilter(QObject *, QEvent *event) override {
        if (event->type() == QEvent::Resize)
            taken << static_cast<QResizeEvent *>(event)->size().width();
        return false;
    }
    QList<int> taken;
};

} // namespace

class ViewportNamedFeaturesTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void theWayIn();
    void railBeamAndNut();
    void hoverSearchAndNothingToShow();
    void aMissIsSaid();
    void theListOfPartsKeepsItsWidth_data();
    void theListOfPartsKeepsItsWidth();
};

VIEWPORT_INIT_TEST_CASE(ViewportNamedFeaturesTest)

// DLG-SKETCH-04.I1, R-SKT-037 C3: Project ▸ From part, by the arrow beside Project, by the command search, and off with Esc.
void ViewportNamedFeaturesTest::theWayIn() {
    FromPart on;
    auto *project = on.tool(u"project"_s);
    QVERIFY(project->menu());
    QCOMPARE(project->menu()->actions().size(), 2);
    QCOMPARE(project->menu()->actions()[1]->text(), u"From part"_s);
    const auto buttons = on.bar().findChildren<ToolButton *>();
    const auto button = std::find_if(buttons.begin(), buttons.end(), [&](ToolButton *one) { return one->defaultAction() == project; });
    QVERIFY(button != buttons.end());
    QCOMPARE((*button)->popupMode(), QToolButton::MenuButtonPopup); // a click on Project is still Project
    project->trigger();
    QCOMPARE(on.mode().tool(), u"project"_s);
    on.press(Qt::Key_Escape);

    on.start();
    QCOMPARE(on.mode().tool(), u"project_from_part"_s);
    QVERIFY(project->isChecked());
    QVERIFY2(on.hint().startsWith(u"Click a part to list its named features"_s), qPrintable(on.hint()));
    on.press(Qt::Key_Escape);
    QVERIFY(on.mode().tool().isEmpty());
    QVERIFY(!project->isChecked());

    const auto found = on.bar().searchEntries(true);
    QVERIFY(std::any_of(found.begin(), found.end(), [](const auto &one) { return one.id == u"sketch-project_from_part" && one.name == u"Project from part"; }));
    on.bar().use(u"sketch-project_from_part"_s);
    QCOMPARE(on.mode().tool(), u"project_from_part"_s);
}

// R-SKT-037 TC-1: the rail's two outer V-slots, the beam's end holes and the nut's mounting holes, ticked one by one.
void ViewportNamedFeaturesTest::railBeamAndNut() {
    FromPart on;
    on.start();
    on.click(on.at(40, 40)); // the top of the beam
    QVERIFY(on.card().isVisible());
    QCOMPARE(on.parts().currentText(), u"X beam"_s);
    QCOMPARE(on.rows(), QStringList{u"End holes (4)"_s});
    QVERIFY(on.search().isHidden()); // C7: only for more than 10
    QVERIFY(on.hint().startsWith(u"Tick features to project"_s));

    on.tick(u"End holes (4)"_s);
    QVERIFY(on.closeTo(on.where(u"circle"_s), {{5, 35}, {5, 45}, {75, 35}, {75, 45}}));
    for (const auto &circle : on.shapes(u"circle"_s))
        QCOMPARE(circle["radius"_L1].toDouble(), 2.5);
    QCOMPARE(on.rows(), QStringList{u"End holes (4) ✓"_s}); // S2
    on.project.undo(); // one step
    QVERIFY(rebuilt(on.project));
    QVERIFY(on.shapes(u"circle"_s).isEmpty());
    QCOMPARE(on.rows(), QStringList{u"End holes (4)"_s});
    on.project.redo();
    QVERIFY(rebuilt(on.project));
    QCOMPARE(on.shapes(u"circle"_s).size(), 4);
    QCOMPARE(on.rows(), QStringList{u"End holes (4) ✓"_s});

    on.choose(u"Rail"_s); // E1
    QCOMPARE(on.rows(), (QStringList{u"Outer V-slot, left"_s, u"Outer V-slot, right"_s}));
    on.tick(u"Outer V-slot, left"_s);
    on.tick(u"Outer V-slot, right"_s);
    QVERIFY(on.closeTo(on.where(u"line"_s), {{10, -38}, {70, -38}, {70, -36}, {10, -36}, {10, -38}, {70, -38}, {70, -36}, {10, -36},
                                          {10, -24}, {70, -24}, {70, -22}, {10, -22}, {10, -24}, {70, -24}, {70, -22}, {10, -22}}));
    QCOMPARE(on.shapes(u"line"_s).size(), 8);
    QCOMPARE(on.rows(), (QStringList{u"Outer V-slot, left ✓"_s, u"Outer V-slot, right ✓"_s}));

    on.click(on.at(115, 10)); // another part, while the list is open
    QCOMPARE(on.parts().currentText(), u"Lead screw nut"_s);
    QCOMPARE(on.rows(), QStringList{u"Mounting holes (4)"_s});
    on.tick(u"Mounting holes (4)"_s);
    QCOMPARE(on.shapes(u"circle"_s).size(), 8);
    QVERIFY(on.closeTo(on.where(u"circle"_s), {{5, 35}, {5, 45}, {75, 35}, {75, 45}, {105, 5}, {125, 5}, {105, 15}, {125, 15}}));

    // Each tick was one step: back they go, one feature at a time.
    for (const auto &[lines, circles] : {std::pair{8, 4}, std::pair{4, 4}, std::pair{0, 4}}) {
        on.project.undo();
        QVERIFY(rebuilt(on.project));
        QCOMPARE(on.shapes(u"line"_s).size(), lines);
        QCOMPARE(on.shapes(u"circle"_s).size(), circles);
    }

    // Unticking takes them out again; the rest stays.
    on.choose(u"X beam"_s);
    on.tick(u"End holes (4)"_s);
    QVERIFY(on.shapes(u"circle"_s).isEmpty());
    QCOMPARE(on.rows(), QStringList{u"End holes (4)"_s});

    on.card().findChild<QPushButton *>(u"DLG-SKETCH-04.E4"_s)->click(); // Done
    QVERIFY(!on.card().isVisible());
    QVERIFY(on.mode().tool().isEmpty());
}

// R-SKT-037 TC-4: twelve features behind Cover, "slot" typed, the one left hovered; then Box, which has none.
void ViewportNamedFeaturesTest::hoverSearchAndNothingToShow() {
    FromPart on;
    on.start();
    on.click(on.at(175, 10)); // Cover, over the plate
    QCOMPARE(on.parts().currentText(), u"Cover"_s);
    on.choose(u"Plate"_s);
    QCOMPARE(on.card().rows().size(), 12);
    QVERIFY(on.search().isVisible()); // C7
    QTest::keyClicks(&on.search(), u"slot"_s);
    QCOMPARE(on.rows(), QStringList{u"Guide slot"_s});

    const auto slot = on.at(175, 18); // the middle of its long edge, under Cover
    const int before = on.outlined(slot, 3);
    auto *box = on.card().rows().first();
    QEnterEvent enter(QPointF(4, 4), box->mapTo(&on.window, QPointF(4, 4)), box->mapToGlobal(QPointF(4, 4)));
    QApplication::sendEvent(box, &enter);
    QVERIFY(!on.fromPart().outlined().isEmpty());
    QCOMPARE(on.fromPart().outlinedEdges(), 12); // its rims on top and at the bottom, and the four edges down
    const int lit = on.outlined(slot, 3);
    QVERIFY2(lit > before + 3, qPrintable(u"%1 then %2"_s.arg(before).arg(lit))); // C4: over Cover
    QEvent leave(QEvent::Leave);
    QApplication::sendEvent(box, &leave);
    QVERIFY(on.fromPart().outlined().isEmpty());

    on.click(on.at(230, 10)); // Box
    QCOMPARE(on.parts().currentText(), u"Box"_s);
    QVERIFY(on.card().rows().isEmpty());
    QVERIFY(on.empty().isVisible()); // C6
    QCOMPARE(on.empty().text(), u"This part has no named features · Click its edges or faces instead"_s);
    QVERIFY(on.search().isHidden());
}

// A click beside every part says so, and the tool stays on.
void ViewportNamedFeaturesTest::aMissIsSaid() {
    FromPart on;
    on.start();
    on.click(on.at(90, 70));
    QVERIFY(!on.card().isVisible());
    QVERIFY2(on.hint().contains(u"No part is there"_s), qPrintable(on.hint()));
    QCOMPARE(on.mode().tool(), u"project_from_part"_s);
}

void ViewportNamedFeaturesTest::theListOfPartsKeepsItsWidth_data() {
    QTest::addColumn<int>("percent");
    for (const int percent : {100, 125, 175})
        QTest::addRow("%d %%", percent) << percent;
}

// DLG-SKETCH-04.E1 is as wide as the card. A box that follows its names (QComboBox::AdjustToContents) resizes itself to its own hint 20 ms
// after they change, and is too narrow until the next layout.
void ViewportNamedFeaturesTest::theListOfPartsKeepsItsWidth() {
    QFETCH(const int, percent);
    const auto back = qScopeGuard([before = int(std::lround(interfaceScale() * 100))] { setInterfaceScale(before); });
    setInterfaceScale(percent);
    FromPart on;
    on.start();
    const auto check = [&on](const QString &part) {
        QApplication::processEvents(); // the layout after the filling
        const int wide = on.card().layout()->contentsRect().width();
        QCOMPARE(on.parts().currentText(), part);
        QCOMPARE(on.parts().width(), wide);
        Widths widths(on.parts());
        QTest::qWait(100); // well past those 20 ms
        QVERIFY2(widths.taken.isEmpty(), qPrintable(u"%1 px, then %2 px"_s.arg(wide).arg(widths.taken.value(0))));
    };
    on.click(on.at(40, 40));
    check(u"X beam"_s);
    on.click(on.at(115, 10)); // filled again while it is open
    check(u"Lead screw nut"_s);
    const int hint = on.parts().sizeHint().width();
    QVERIFY(hint < on.parts().width()); // or the box could not have become narrower

    // It still has room for the longest name, which came while the card was open, and gives it back.
    const auto rename = [&on](const QByteArray &name) {
        QVERIFY(runCommand(on.project, "rename_part", R"({"part":"part-4","name":")" + name + "\"}"));
        QVERIFY(rebuilt(on.project));
    };
    rename("Lead screw nut with a flange for the carriage of the long axis");
    check(u"Lead screw nut with a flange for the carriage of the long axis"_s);
    QVERIFY(on.parts().sizeHint().width() > on.parts().fontMetrics().horizontalAdvance(on.parts().currentText()));
    QVERIFY(on.parts().width() >= on.parts().sizeHint().width());
    rename("Lead screw nut");
    check(u"Lead screw nut"_s);
    QCOMPARE(on.parts().sizeHint().width(), hint);
}

QTEST_MAIN(ViewportNamedFeaturesTest)
#include "viewport_named_features_test.moc"
