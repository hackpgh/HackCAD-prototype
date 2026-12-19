// The card about a rule that cannot hold beside the others, and the note about one that the sketch keeps to already
// (R-SKT-023 TC-3, R-SKT-024 TC-4 and TC-5, R-SKT-025 TC-1, DLG-SKETCH-03, UXR-SKETCH-003).
#include "drawn_fixture.h"
#include "interface_scale.h"
#include "rule_list.h"
#include "sketch_clash_card.h"
#include "theme.h"

#include <QElapsedTimer>
#include <QLayout>
#include <QMenu>
#include <QPushButton>

#include <algorithm>
#include <cmath>

namespace {

// 60 x 30 with an upright construction line between its long sides, and both halves 30 wide.
const QByteArray HALVES = R"({"id":"line-1","kind":"line","start":[-30,-15],"end":[30,-15]},{"id":"line-2","kind":"line","start":[30,-15],"end":[30,15]},
    {"id":"line-3","kind":"line","start":[30,15],"end":[-30,15]},{"id":"line-4","kind":"line","start":[-30,15],"end":[-30,-15]},
    {"id":"line-5","kind":"line","start":[0,-15],"end":[0,15],"construction":true})";
const QByteArray LEVEL = R"({"id":"j-1","type":"coincident","refs":[{"entity":"line-1","at":"end"},{"entity":"line-2","at":"start"}]},
    {"id":"j-2","type":"coincident","refs":[{"entity":"line-2","at":"end"},{"entity":"line-3","at":"start"}]},
    {"id":"j-3","type":"coincident","refs":[{"entity":"line-3","at":"end"},{"entity":"line-4","at":"start"}]},
    {"id":"j-4","type":"coincident","refs":[{"entity":"line-4","at":"end"},{"entity":"line-1","at":"start"}]},
    {"id":"h-1","type":"horizontal","refs":[{"entity":"line-1"}]},{"id":"v-2","type":"vertical","refs":[{"entity":"line-2"}]},
    {"id":"h-3","type":"horizontal","refs":[{"entity":"line-3"}]},{"id":"v-4","type":"vertical","refs":[{"entity":"line-4"}]},
    {"id":"o-1","type":"on","refs":[{"entity":"line-5","at":"start"},{"entity":"line-1"}]},{"id":"v-5","type":"vertical","refs":[{"entity":"line-5"}]})";
const QByteArray PARTS = R"(,{"id":"w-1","type":"horizontal_distance","refs":[{"entity":"line-1","at":"start"},{"entity":"line-5","at":"start"}],"value":30},
    {"id":"w-2","type":"horizontal_distance","refs":[{"entity":"line-5","at":"start"},{"entity":"line-1","at":"end"}],"value":30})";
const QByteArray WIDTH = R"(,{"id":"w-3","type":"length","refs":[{"entity":"line-1"}],"value":60})";

struct Asked : Drawn {
    explicit Asked(QSize size = {1440, 900}) : Drawn(size) {}

    SketchRules &all() { return mode().rules(); }
    SketchClashCard &card() { return *view.findChild<SketchClashCard *>(); }
    QPushButton *button(const QString &name) { return card().findChild<QPushButton *>(name); }
    QPushButton *keepNew() { return button(u"DLG-SKETCH-03.E3"_s); }
    QPushButton *others() { return button(u"DLG-SKETCH-03.E6"_s); }
    QPushButton *keepOld() { return button(u"DLG-SKETCH-03.E4"_s); }
    QPushButton *measure() { return button(u"DLG-SKETCH-03.E5"_s); }
    QMenu *menu() { return card().findChild<QMenu *>(); }
    QLabel *looking() { return card().findChild<QLabel *>(u"DLG-SKETCH-03.E7"_s); }
    // Until the ways after the first are found beside the window.
    bool waysFound() {
        return QTest::qWaitFor([this] { return !all().question() || !all().question()->looking; }, 20000);
    }
    QString why() { return card().findChild<QLabel *>(u"DLG-SKETCH-03.E2"_s)->accessibleName(); }
    // What the field of the Dimension tool does, without the tool.
    bool width(double size) { return all().add(u"length"_s, {{u"line-1"_s, {}}}, size); }
    const std::vector<SketchMarks::Mark> &marks() {
        view.offScreen();
        return mode().marks().marks();
    }
    QList<QRect> red() {
        QList<QRect> found;
        for (const auto &mark : marks())
            if (mark.sign.tone == SketchSign::Tone::wrong)
                found << mark.box.toAlignedRect();
        return found;
    }
    // How far the card is from the nearest of the red marks.
    double away() {
        double least = 1e9;
        const auto place = card().geometry();
        for (const auto &mark : red())
            least = std::min(least, std::hypot(std::max({place.left() - mark.right(), mark.left() - place.right(), 0}),
                                               std::max({place.top() - mark.bottom(), mark.top() - place.bottom(), 0})));
        return least;
    }
    bool covers() {
        const auto marks = red();
        return std::any_of(marks.begin(), marks.end(), [&](const QRect &mark) { return mark.intersects(card().geometry()); });
    }
    bool coversEdges() {
        for (int i = 0; i <= 100; ++i)
            for (const double y : {-15.0, 15.0})
                if (card().geometry().contains(at(-30 + 0.6 * i, y).toPoint()))
                    return true;
        return false;
    }
    double wide() {
        const auto edge = shapes(u"line"_s).first();
        return apart(point(edge["start"_L1]), point(edge["end"_L1]));
    }
    QByteArray saved() { return project.query(u"sketch"_s, asked()).value_or(QByteArray()); }
};

int count(const QImage &picture, const QColor &colour) {
    int found = 0;
    for (int y = 0; y < picture.height(); ++y)
        for (int x = 0; x < picture.width(); ++x)
            found += difference(picture.pixel(x, y), colour.rgb()) <= 12;
    return found;
}

} // namespace

class ViewportClashTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanup() { setInterfaceScale(100); }
    void aWidthAgainstItsHalves();
    void keepNewIsPreviewedAndOneStep();
    void anotherRuleInstead();
    void theOtherWaysComeBeside();
    void onlyMeasured();
    void aSizeThatChanges();
    void noThirdButtonForARule();
    void severalRulesGoTogether();
    void aClickElsewhereChangesNothing();
    void theKeysAreEnough();
    void aRuleThatIsNamedIsLit();
    void theListHasItToo();
    void anotherToolKeepsTheOld();
    void besideWhatItIsAbout_data();
    void besideWhatItIsAbout();
    void allTextsFit();
    void aRepeatedRuleIsDropped();
};

VIEWPORT_INIT_TEST_CASE(ViewportClashTest)

// R-SKT-023 TC-3
void ViewportClashTest::aWidthAgainstItsHalves() {
    Asked on;
    on.openWith(HALVES, LEVEL + PARTS);
    const auto before = on.saved();
    // The Dimension tool places the width the halves decide as a reference (R-SKT-049 C3), so it comes as a rule.
    QVERIFY(!on.width(50));
    QVERIFY(on.card().isVisible());
    QCOMPARE(on.why(), u"Width is 50, but the two halves are 30 + 30 = 60"_s);
    QCOMPARE(on.keepNew()->text(), u"Keep 50 · removes: right half is 30"_s);
    QCOMPARE(on.keepOld()->text(), u"Keep 60"_s);
    QCOMPARE(on.measure()->text(), u"Show (60), don't enforce it"_s);
    QVERIFY2(on.hint().startsWith(u"Remove one of the rules in red"_s), qPrintable(on.hint()));
    QStringList sizes;
    for (const auto &mark : on.marks())
        if (mark.sign.tone == SketchSign::Tone::wrong && !mark.sign.text.isEmpty())
            sizes << mark.sign.text;
    sizes.sort();
    QCOMPARE(sizes.size(), 3);
    QVERIFY2(sizes.contains(u"50"_s) || sizes.contains(u"50 mm"_s), qPrintable(sizes.join(u'|')));
    QVERIFY(on.away() <= 200);
    QVERIFY(!on.covers());

    on.wheel(on.at(10, 0), 2);
    on.view.offScreen();
    QVERIFY(on.card().isVisible());
    QVERIFY(on.away() <= 200);
    on.drag(Qt::RightButton, on.at(0, 0), on.at(0, 0) + QPointF(60, 40));
    on.view.offScreen();
    QVERIFY(on.card().isVisible());
    QCOMPARE(on.saved(), before);

    on.press(Qt::Key_Escape);
    QVERIFY(!on.card().isVisible());
    QVERIFY(on.mode().sketch());
    QCOMPARE(on.saved(), before);
    QVERIFY(on.red().isEmpty());
    QVERIFY(on.view.hasFocus());
}

// R-SKT-024 TC-4
void ViewportClashTest::keepNewIsPreviewedAndOneStep() {
    Asked on;
    on.openWith(HALVES, LEVEL + PARTS);
    const auto before = on.saved();
    QVERIFY(!on.width(50));
    const auto accent = viewColours(on.view.palette()).accent;
    const int without = count(on.view.offScreen(), accent);
    QEnterEvent enter({5, 5}, {5, 5}, on.keepNew()->mapToGlobal(QPointF(5, 5)));
    QApplication::sendEvent(on.keepNew(), &enter);
    QVERIFY(count(on.view.offScreen(), accent) > without + 100);
    QCOMPARE(on.saved(), before);
    QEvent leave(QEvent::Leave);
    QApplication::sendEvent(on.keepNew(), &leave);
    QCOMPARE(count(on.view.offScreen(), accent), without);

    on.keepNew()->click();
    QVERIFY(!on.card().isVisible());
    QVERIFY(std::abs(on.wide() - 50) < 1e-6);
    QCOMPARE(on.rules().count(u"horizontal_distance"_s), 1);
    QCOMPARE(on.rules().count(u"length"_s), 1);
    on.project.undo();
    QCOMPARE(on.saved(), before);
    QVERIFY(!on.card().isVisible());
}

// DLG-SKETCH-03.S2
void ViewportClashTest::anotherRuleInstead() {
    Asked on;
    on.openWith(HALVES, LEVEL + PARTS);
    QVERIFY(!on.width(50));
    QVERIFY(on.waysFound());
    QVERIFY(!on.looking()->isVisible());
    QVERIFY(on.others()->isVisible());
    QCOMPARE(on.menu()->actions().size(), 1);
    QCOMPARE(on.menu()->actions().first()->text(), u"Left half is 30"_s);
    on.menu()->actions().first()->trigger();
    QVERIFY(std::abs(on.wide() - 50) < 1e-6);
    QVERIFY(on.all().row(u"w-2"_s));
    QVERIFY(!on.card().isVisible());
}

// R-SKT-023 TC-7: the card comes with its first way, and the others follow without taking the focus or changing anything.
void ViewportClashTest::theOtherWaysComeBeside() {
    Asked on;
    on.openWith(HALVES, LEVEL + PARTS);
    const auto before = on.saved();
    QVERIFY(!on.width(50));
    QVERIFY(on.card().isVisible());
    QVERIFY(on.all().question()->looking);
    QCOMPARE(on.all().question()->ways.size(), 1);
    QVERIFY(!on.others()->isVisible());
    QVERIFY(on.looking()->isVisible());
    QCOMPARE(on.looking()->text(), u"Looking for other ways…"_s);
    QCOMPARE(on.window.focusWidget(), on.keepOld());
    QCOMPARE(on.saved(), before);

    QVERIFY(on.waysFound());
    QCOMPARE(on.all().question()->ways.size(), 2);
    QVERIFY(on.others()->isVisible());
    QVERIFY(!on.looking()->isVisible());
    QCOMPARE(on.menu()->actions().size(), 1);
    QCOMPARE(on.window.focusWidget(), on.keepOld()); // still
    QVERIFY(on.card().geometry().bottom() <= on.view.height());
    QCOMPARE(on.saved(), before);

    // A way chosen while they are looked for ends the search: nothing comes after it.
    on.keepOld()->click();
    QVERIFY(!on.width(50));
    QVERIFY(on.all().question()->looking);
    on.keepNew()->click();
    QVERIFY(!on.card().isVisible());
    QVERIFY(!on.all().question());
    QTest::qWait(200);
    QVERIFY(!on.card().isVisible());
    QVERIFY(std::abs(on.wide() - 50) < 1e-6);
    on.project.undo();
    QCOMPARE(on.saved(), before);

    // And so does Esc, which keeps the drawing as it was.
    QVERIFY(!on.width(50));
    on.press(Qt::Key_Escape);
    QVERIFY(!on.all().question());
    QTest::qWait(200);
    QVERIFY(!on.card().isVisible());
    QCOMPARE(on.saved(), before);
}

// R-SKT-024.C5
void ViewportClashTest::onlyMeasured() {
    Asked on;
    on.openWith(HALVES, LEVEL + PARTS);
    const auto before = on.saved();
    QVERIFY(!on.width(50));
    on.measure()->click();
    QVERIFY(std::abs(on.wide() - 60) < 1e-6);
    const auto &rows = on.all().rows();
    const auto found = std::find_if(rows.begin(), rows.end(), [](const SketchRow &row) { return !row.driving; });
    QVERIFY(found != rows.end());
    QVERIFY2(found->text.contains(u"(60"_s) || found->size.contains(u"(60"_s), qPrintable(found->text + u'|' + found->size));
    on.project.undo();
    QCOMPARE(on.saved(), before);
}

// R-SKT-023.C1 and R-SKT-024.C4 for a size that was there
void ViewportClashTest::aSizeThatChanges() {
    Asked on;
    const QByteArray one = R"(,{"id":"w-1","type":"horizontal_distance","refs":[{"entity":"line-1","at":"start"},{"entity":"line-5","at":"start"}],"value":30},
        {"id":"e-1","type":"midpoint","refs":[{"entity":"line-5","at":"start"},{"entity":"line-1"}]})";
    on.openWith(HALVES, LEVEL + one);
    const auto before = on.saved();
    QVERIFY(!on.width(50));
    on.keepOld()->click();
    QCOMPARE(on.saved(), before);
    QVERIFY(on.all().change(u"w-1"_s, 25)); // nothing is against it
    QVERIFY(std::abs(on.wide() - 50) < 1e-6);

    // One that others are against: the width, 60, beside both halves.
    Asked other;
    other.openWith(HALVES, LEVEL + QByteArray(R"(,{"id":"w-1","type":"horizontal_distance","refs":[{"entity":"line-1","at":"start"},{"entity":"line-5","at":"start"}],"value":20})") + WIDTH +
                       R"(,{"id":"w-2","type":"horizontal_distance","refs":[{"entity":"line-5","at":"start"},{"entity":"line-1","at":"end"}],"value":40})");
    const auto was = other.saved();
    QVERIFY(!other.all().change(u"w-3"_s, 50));
    QVERIFY2(other.keepNew()->text().startsWith(u"Keep 50"_s), qPrintable(other.keepNew()->text()));
    QCOMPARE(other.keepOld()->text(), u"Keep 60"_s);
    QCOMPARE(other.saved(), was);
    other.keepOld()->click();
    QCOMPARE(other.saved(), was);
    QVERIFY(!other.all().change(u"w-3"_s, 50));
    other.keepNew()->click();
    QVERIFY(std::abs(other.wide() - 50) < 1e-6);
    other.project.undo();
    QCOMPARE(other.saved(), was);
}

// R-SKT-024 TC-5
void ViewportClashTest::noThirdButtonForARule() {
    Asked on;
    on.openWith(HALVES, LEVEL);
    const auto before = on.saved();
    on.pick(15, 15);
    on.press(Qt::Key_V, Qt::ShiftModifier);
    QVERIFY(on.card().isVisible());
    QVERIFY(on.keepNew()->isVisible());
    QVERIFY(on.keepOld()->isVisible());
    QVERIFY(!on.measure()->isVisible());
    QVERIFY(!on.others()->isVisible());
    QVERIFY(on.waysFound());
    QVERIFY(!on.others()->isVisible());
    QVERIFY(on.looking()->isVisible());
    QCOMPARE(on.looking()->text(), u"No other rule can go instead"_s);
    QVERIFY2(on.keepNew()->text().startsWith(u"Keep the new rule · removes: "_s), qPrintable(on.keepNew()->text()));
    QVERIFY(on.keepNew()->text().contains(u"top edge is horizontal"_s));
    QCOMPARE(on.keepOld()->text(), u"Keep the drawing as it is"_s);
    QVERIFY(on.red().size() >= 2);
    on.keepOld()->click();
    QCOMPARE(on.saved(), before);
}

// A card with more than one rule to a way out names them all.
void ViewportClashTest::severalRulesGoTogether() {
    Asked on;
    on.openWith(HALVES, LEVEL);
    const auto rules = on.rules().size();
    on.pick(30, 5);
    on.press(Qt::Key_H, Qt::ShiftModifier);
    QVERIFY(on.card().isVisible());
    const auto question = *on.all().question();
    for (const auto &rule : question.ways.first().rules)
        QVERIFY(on.all().row(rule));
    QVERIFY2(on.keepNew()->text().contains(question.ways.first().removes), qPrintable(on.keepNew()->text()));
    on.keepNew()->click();
    QCOMPARE(on.rules().size(), rules - question.ways.first().rules.size() + 1);
    on.project.undo();
    QCOMPARE(on.rules().size(), rules);
}

void ViewportClashTest::aClickElsewhereChangesNothing() {
    Asked on;
    on.openWith(HALVES, LEVEL + PARTS);
    const auto before = on.saved();
    QVERIFY(!on.width(50));
    const auto shown = on.card().geometry();
    const auto distant = shown.center().x() < on.view.width() / 2 ? QPointF(on.view.width() * 0.75, on.view.height() * 0.8) : QPointF(on.view.width() * 0.2, on.view.height() * 0.8);
    on.click(distant);
    on.pull(-30, 0, -45, 5); // an edge
    QVERIFY(on.card().isVisible());
    QVERIFY(on.mode().picks().items().isEmpty());
    QCOMPARE(on.saved(), before);
    on.press(Qt::Key_Delete);
    QVERIFY(on.card().isVisible());
    QCOMPARE(on.saved(), before);
}

// DLG-SKETCH-03.A1
void ViewportClashTest::theKeysAreEnough() {
    Asked on;
    on.openWith(HALVES, LEVEL + PARTS);
    on.view.setFocus();
    QVERIFY(!on.width(50));
    QVERIFY(on.waysFound());
    QCOMPARE(on.window.focusWidget(), on.keepOld()); // Enter at once changes nothing
    on.press(Qt::Key_Tab);
    QCOMPARE(on.window.focusWidget(), on.measure());
    on.press(Qt::Key_Tab);
    QCOMPARE(on.window.focusWidget(), on.keepNew());
    on.press(Qt::Key_Down);
    QCOMPARE(on.window.focusWidget(), on.others());
    on.press(Qt::Key_Up);
    on.view.setFocus(); // as after a click in the view
    on.press(Qt::Key_Tab);
    QCOMPARE(on.window.focusWidget(), on.keepOld());
    on.press(Qt::Key_Up);
    on.press(Qt::Key_Up);
    QCOMPARE(on.window.focusWidget(), on.keepNew());
    on.press(Qt::Key_Return);
    QVERIFY(!on.card().isVisible());
    QVERIFY(std::abs(on.wide() - 50) < 1e-6);
    QVERIFY(on.view.hasFocus());
}

// DLG-SKETCH-03.E2
void ViewportClashTest::aRuleThatIsNamedIsLit() {
    Asked on;
    on.openWith(HALVES, LEVEL + PARTS);
    QVERIFY(!on.width(50));
    auto *why = on.card().findChild<QLabel *>(u"DLG-SKETCH-03.E2"_s);
    emit why->linkHovered(u"w-2"_s);
    QCOMPARE(on.all().lit(), u"w-2"_s);
    emit why->linkHovered({});
    QVERIFY(on.all().lit().isEmpty());
}

void ViewportClashTest::theListHasItToo() {
    Asked on;
    on.openWith(HALVES, LEVEL + PARTS);
    const auto listed = [&] {
        QStringList found;
        for (const auto *row : on.window.findChild<RuleList *>()->findChildren<QWidget *>(u"rule"_s))
            if (row->isVisible())
                found << row->accessibleName();
        return found;
    };
    const auto before = listed();
    QVERIFY(!on.width(50));
    QCOMPARE(listed().size(), before.size() + 1);
    QCOMPARE(listed().filter(u"not added yet"_s).size(), 1);
    on.press(Qt::Key_Escape);
    QCOMPARE(listed(), before);
}

void ViewportClashTest::anotherToolKeepsTheOld() {
    Asked on;
    on.openWith(HALVES, LEVEL + PARTS);
    const auto before = on.saved();
    QVERIFY(!on.width(50));
    on.mode().useTool(u"line"_s);
    QVERIFY(!on.card().isVisible());
    QCOMPARE(on.saved(), before);
    on.press(Qt::Key_Escape);
    QVERIFY(!on.width(50));
    QVERIFY(on.card().isVisible()); // and again
    on.project.undo();
    QVERIFY(!on.card().isVisible());
}

void ViewportClashTest::besideWhatItIsAbout_data() {
    QTest::addColumn<QSize>("size");
    QTest::addColumn<int>("scale");
    QTest::addColumn<double>("zoom");
    for (const QSize size : {QSize(1280, 800), QSize(1440, 900)})
        for (const int scale : {100, 150, 200})
            for (const double zoom : {2.0, 4.0, 9.0})
                QTest::addRow("%d wide, %d %%, %.0f px to the mm", size.width(), scale, zoom) << size << scale << zoom;
}

// It stays inside the view, off what can be pressed, and off the red items where there is room.
void ViewportClashTest::besideWhatItIsAbout() {
    QFETCH(const QSize, size);
    QFETCH(const int, scale);
    QFETCH(const double, zoom);
    Asked on(size);
    setInterfaceScale(scale);
    on.window.resize(size);
    on.openWith(HALVES, LEVEL + PARTS);
    QCoreApplication::processEvents();
    on.view.setCamera({{0, 0, 0}, 0, 90, on.view.height() / zoom, false});
    QVERIFY(!on.width(50));
    on.view.offScreen();
    QCoreApplication::processEvents();
    on.view.offScreen();
    const auto place = on.card().geometry();
    const auto told = u"card %1,%2 %3x%4 in %5x%6"_s.arg(place.x()).arg(place.y()).arg(place.width()).arg(place.height()).arg(on.view.width()).arg(on.view.height());
    QVERIFY2(on.view.rect().contains(place), qPrintable(told));
    if (scale == 100 && zoom < 5) {
        QVERIFY2(!on.covers() && !on.coversEdges(), qPrintable(told));
        QVERIFY2(on.away() <= 200, qPrintable(told));
    }
}

// With letters of many widths, as on other systems, every line of every text has its place.
void ViewportClashTest::allTextsFit() {
    Asked on;
    on.openWith(HALVES, LEVEL);
    on.pick(30, 5);
    on.press(Qt::Key_H, Qt::ShiftModifier);
    QVERIFY(on.card().isVisible());
    for (int size = 9; size <= 22; ++size) {
        auto font = on.card().font();
        font.setPixelSize(size);
        on.card().setFont(font);
        for (auto *button : on.card().findChildren<QPushButton *>())
            button->setFont(font);
        on.card().resize(on.card().sizeIn(on.view.size()));
        on.card().layout()->activate();
        for (const auto *button : on.card().findChildren<SentenceButton *>())
            if (button->isVisible())
                QVERIFY2(button->height() >= button->heightForWidth(button->width()), qPrintable(u"%1 px: %2"_s.arg(size).arg(button->text())));
        const auto *why = on.card().findChild<QLabel *>(u"DLG-SKETCH-03.E2"_s);
        QVERIFY(why->height() >= why->heightForWidth(why->width()));
    }
}

// R-SKT-025 TC-1
void ViewportClashTest::aRepeatedRuleIsDropped() {
    Asked on;
    on.openWith(HALVES, LEVEL);
    const auto rules = on.rules();
    const auto step = on.project.undoStep()->name;
    on.pick(15, -15);
    QElapsedTimer since; // a little before the note
    since.start();
    on.press(Qt::Key_H, Qt::ShiftModifier);
    const auto note = on.hint();
    QVERIFY2(note.contains(u"horizontal already, so this rule wasn't added"_s), qPrintable(note));
    QVERIFY(!on.card().isVisible());
    QCOMPARE(on.rules(), rules);
    QCOMPARE(on.project.undoStep()->name, step);
    on.press(Qt::Key_Escape); // something else
    QTest::qWait(3000);
    if (since.elapsed() < 3900)
        QCOMPARE(on.hint(), note);
    QTRY_VERIFY(on.hint() != note);
    QVERIFY(since.elapsed() >= 4000);
}

QTEST_MAIN(ViewportClashTest)
#include "viewport_clash_test.moc"
