// The process of each body in the window (SCR-WOOD-09, SCR-SHELL-02.E5): the chip in the model tree, its menu, the filter, the look of
// a body that is a reference by choice, and the chip in the properties. R-FAB-001 TC-3.
#include "app_window.h"
#include "imported_bodies.h"
#include "import_mode.h"
#include "left_behind.h"
#include "model_tree.h"
#include "process_chips.h"
#include "theme.h"
#include "waiting.h"

#include "renderer.h"

#include <QAction>
#include <QComboBox>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMenu>
#include <QTreeWidget>
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <memory>
#include <utility>
#include <vector>

class ProcessChipsTest : public QObject {
    Q_OBJECT
private slots:
    void sevenChips();
    void everyWordAndColour();
    void allSelectedBodiesInOneStep();
    void theMenuOfTheRow();
    void theFilter();
    void aReferenceByChoice();
    void theChipInTheProperties();
    void noBodyNoChip();
    void manyBodies();
};

namespace {

const QStringList PROCESSES{u"print"_s, u"cut"_s, u"laser"_s, u"cnc"_s, u"cast"_s, u"bought"_s, u"ref"_s};
const QStringList WORDS{u"print"_s, u"cut"_s, u"laser"_s, u"CNC"_s, u"cast"_s, u"bought"_s, u"ref"_s};

// A project with one body of each process: extrude-1 is printed, extrude-7 a reference.
struct Seven : AppWindow {
    ModelTree &tree = *window.findChild<ModelTree *>();
    QTreeWidget &rows = *tree.findChild<QTreeWidget *>(u"parts"_s);

    explicit Seven(int bodies = 7) {
        for (int i = 0; i < bodies; ++i)
            add(PROCESSES[i % 7]);
        settleLayout();
    }
    void add(const QString &process) {
        const auto number = QByteArray::number(++count);
        QVERIFY(runCommand(project, "create_part", R"({"name":"Body )" + number + "\"}"));
        QVERIFY(runCommand(project, "add_extrude", R"({"part":"part-)" + number + R"(","width":"20","depth":"20","distance":"5"})"));
        if (process != u"print"_s)
            QVERIFY(runCommand(project, "set_process", R"({"bodies":["extrude-)" + number + R"("],"process":")" + process.toUtf8() + "\"}"));
    }
    QTreeWidgetItem *row(int number) const {
        return rows.topLevelItem(number - 1)->child(0);
    }
    ProcessChip *chip(int number) const { return qobject_cast<ProcessChip *>(rows.itemWidget(row(number), 2)); }
    // The process of a body, as the core has it.
    QString process(int number) const {
        const auto view = QJsonDocument::fromJson(project.query(u"print_processes"_s).value_or(QByteArray())).object();
        for (const auto &body : view[u"bodies"_s].toArray())
            if (body[u"id"_s].toString() == u"extrude-%1"_s.arg(number))
                return body[u"process"_s].toString();
        return {};
    }
    void select(const QList<int> &numbers) {
        std::vector<render::Item> items;
        for (const int number : numbers)
            items.push_back({u"extrude-%1"_s.arg(number).toStdString(), render::Kind::body, 0});
        window.selection().set(std::move(items));
    }
    // Clicks a chip, and chooses in the menu that it opens.
    void choose(ProcessChip &chip, const QString &wanted) {
        QTest::mouseClick(&chip, Qt::LeftButton);
        auto *menu = window.findChild<QMenu *>(u"SCR-WOOD-09.E2"_s);
        QVERIFY(menu);
        QTRY_VERIFY(menu->isVisible());
        auto *action = menu->findChild<QAction *>(u"process-"_s + wanted);
        QVERIFY(action);
        QTest::mouseClick(menu, Qt::LeftButton, {}, menu->actionGeometry(action).center());
        QTRY_VERIFY(!window.findChild<QMenu *>(u"SCR-WOOD-09.E2"_s));
    }
    int count = 0;
};

double light(const QColor &colour) {
    const auto part = [](double value) { return value <= 0.04045 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4); };
    return 0.2126 * part(colour.redF()) + 0.7152 * part(colour.greenF()) + 0.0722 * part(colour.blueF());
}
double contrast(const QColor &one, const QColor &other) {
    const auto [low, high] = std::minmax({light(one), light(other)});
    return (high + 0.05) / (low + 0.05);
}

} // namespace

// R-FAB-001 TC-3 (C6)
void ProcessChipsTest::sevenChips() {
    Seven app;
    for (int i = 1; i <= 7; ++i) {
        const auto *chip = app.chip(i);
        QVERIFY2(chip, qPrintable(WORDS[i - 1]));
        QCOMPARE(chip->text(), WORDS[i - 1]);
        QCOMPARE(chip->accessibleName(), u"Process: "_s + WORDS[i - 1]);
        QCOMPARE(chip->objectName(), u"processChip"_s);
        QVERIFY(chip->isVisible());
    }
    app.choose(*app.chip(1), u"cut"_s);
    QCOMPARE(app.process(1), u"cut"_s);
    QCOMPARE(app.chip(1)->accessibleName(), u"Process: cut"_s);
    app.project.undo();
    QCOMPARE(app.chip(1)->accessibleName(), u"Process: print"_s);
}

// R-FAB-001 C6: the hue of each process, readable in every theme; the word is there in all of them (SCR-WOOD-09 A1).
void ProcessChipsTest::everyWordAndColour() {
    for (const auto theme : {Theme::Light, Theme::Dark, Theme::HighContrast}) {
        const auto palette = themePalette(theme);
        QSet<QRgb> colours;
        for (qsizetype i = 0; i < PROCESSES.size(); ++i) {
            QCOMPARE(processWord(PROCESSES[i]), WORDS[i]);
            const auto colour = processColour(PROCESSES[i], palette);
            colours.insert(colour.rgb());
            for (const auto role : {QPalette::Window, QPalette::Base})
                QVERIFY2(contrast(colour, palette.color(role)) >= 4.5, qPrintable(u"%1 in theme %2: %3"_s.arg(PROCESSES[i]).arg(int(theme)).arg(contrast(colour, palette.color(role)))));
        }
        if (theme != Theme::HighContrast)
            QCOMPARE(colours.size(), 7);
    }
    const auto light = themePalette(Theme::Light);
    const QHash<QString, std::pair<int, int>> hues{{u"print"_s, {200, 225}}, {u"cut"_s, {30, 50}}, {u"laser"_s, {345, 360}}, {u"cnc"_s, {10, 29}}, {u"bought"_s, {310, 335}}};
    for (const auto &[process, hue] : hues.asKeyValueRange())
        QVERIFY2(processColour(process, light).hslHue() >= hue.first && processColour(process, light).hslHue() <= hue.second, qPrintable(process));
}

// R-FAB-001 C4, SCR-WOOD-09 I1, I2.
void ProcessChipsTest::allSelectedBodiesInOneStep() {
    Seven app;
    app.select({1, 3, 5});
    app.choose(*app.chip(3), u"cnc"_s);
    for (const int one : {1, 3, 5})
        QCOMPARE(app.process(one), u"cnc"_s);
    QCOMPARE(app.process(2), u"cut"_s);
    app.project.undo();
    QCOMPARE(app.process(1), u"print"_s);
    QCOMPARE(app.process(3), u"laser"_s);
    QCOMPARE(app.process(5), u"cast"_s);

    app.select({1, 3});
    app.choose(*app.chip(5), u"bought"_s); // the chip of a body that is not among them
    QCOMPARE(app.process(5), u"bought"_s);
    QCOMPARE(app.process(1), u"print"_s);

    // The line that is checked already changes nothing, and is no step.
    const auto revision = app.project.query(u"print_processes"_s);
    app.select({2});
    app.choose(*app.chip(2), u"cut"_s);
    app.project.undo();
    QCOMPARE(app.process(5), u"cast"_s);
}

// SCR-WOOD-09 E2: the seven lines, the present one checked; the same in the menu of the row, for the keyboard, and there too for a reference.
void ProcessChipsTest::theMenuOfTheRow() {
    Seven app;
    for (const int number : {2, 7}) {
        const std::unique_ptr<QMenu> menu(app.tree.rowMenu(u"extrude-%1"_s.arg(number)));
        const auto *processes = menu->findChild<QMenu *>(u"process"_s);
        QVERIFY(processes);
        QCOMPARE(processes->title(), u"Process"_s);
        QStringList lines;
        for (const auto &process : PROCESSES) {
            const auto *action = processes->findChild<QAction *>(u"process-"_s + process);
            QVERIFY2(action, qPrintable(process));
            QCOMPARE(action->isChecked(), process == PROCESSES[number - 1]);
            QVERIFY(action->isEnabled());
            lines << action->text().section(u'\t', 0, 0);
            QCOMPARE(action->text().section(u'\t', 1), WORDS[PROCESSES.indexOf(process)]); // the word of the chip, at the end of the line
        }
        QCOMPARE(lines, (QStringList{u"3D printed"_s, u"Cut from stock in the wood shop"_s, u"Laser cut or engraved from sheet"_s, u"Machined on a CNC"_s,
                                     u"Cast from a pattern, then machined"_s, u"A library part you buy"_s, u"Reference only: checked, never made"_s}));
    }
}

// SCR-WOOD-09 E3, S2.
void ProcessChipsTest::theFilter() {
    Seven app;
    auto *filter = app.find<QComboBox>(u"SCR-WOOD-09.E3"_s);
    QVERIFY(filter && filter->isVisible());
    QCOMPARE(filter->count(), 8); // All, and the seven in use
    QCOMPARE(filter->currentText(), u"All"_s);
    const auto choose = [&](const QString &process) {
        filter->setCurrentIndex(filter->findData(process));
        emit filter->activated(filter->currentIndex());
    };
    const auto shown = [&] {
        QStringList names;
        for (int i = 0; i < app.rows.topLevelItemCount(); ++i)
            if (!app.rows.topLevelItem(i)->isHidden())
                names << app.rows.topLevelItem(i)->text(0);
        return names;
    };
    auto *line = app.find<QLabel>(u"processFiltered"_s);
    QVERIFY(line && !line->isVisible());
    choose(u"print"_s);
    QCOMPARE(shown(), QStringList{u"Body 1"_s});
    QVERIFY(line->isVisible());
    QVERIFY2(line->text().contains(u"Showing print only"_s), qPrintable(line->text()));
    // Another body of the process comes, and one goes: the list follows.
    app.add(u"print"_s);
    QCOMPARE(shown(), (QStringList{u"Body 1"_s, u"Body 8"_s}));
    emit line->linkActivated(u"all"_s);
    QCOMPARE(shown().size(), 8);
    QVERIFY(!line->isVisible());
    QCOMPARE(filter->currentText(), u"All"_s);
    // A process that no body has any longer is left out, and the filter falls back to All.
    choose(u"laser"_s);
    QVERIFY(runCommand(app.project, "set_process", R"({"bodies":["extrude-3"],"process":"cut"})"));
    QCOMPARE(filter->currentText(), u"All"_s);
    QCOMPARE(filter->findData(u"laser"_s), -1);
    QCOMPARE(shown().size(), 8);
}

// SCR-WOOD-09 S1: grey and see-through in the view, and a lock in the tree; it stays a body that can be changed back.
void ProcessChipsTest::aReferenceByChoice() {
    Seven app;
    QVERIFY(app.project.waitForRebuild());
    QVERIFY(!app.row(7)->icon(0).isNull());
    QVERIFY(app.row(7)->toolTip(0).contains(u"Reference only"_s));
    QVERIFY(app.row(6)->icon(0).isNull());
    render::View view;
    const auto colours = viewColours(QApplication::palette());
    auto &bodies = app.window.findChild<ImportMode *>()->bodies();
    bodies.draw(view, colours);
    QVERIFY(view.colours.contains("extrude-7"));
    QVERIFY(view.colours["extrude-7"].alpha < 1);
    QVERIFY(!view.colours.contains("extrude-6"));
    app.choose(*app.chip(7), u"print"_s);
    QVERIFY(app.row(7)->icon(0).isNull());
    view.colours.clear();
    bodies.draw(view, colours);
    QVERIFY(!view.colours.contains("extrude-7"));
}

// The Properties row of the mockup: the process of the body that is selected alone.
void ProcessChipsTest::theChipInTheProperties() {
    Seven app;
    auto *row = app.find(u"processOfBody"_s);
    QVERIFY(row && !row->isVisible());
    app.select({3});
    QVERIFY(row->isVisible());
    auto *chip = row->findChild<ProcessChip *>();
    QVERIFY(chip);
    QCOMPARE(chip->text(), u"laser"_s);
    QVERIFY(chip->focusPolicy() & Qt::TabFocus);
    app.choose(*chip, u"cast"_s);
    QCOMPARE(app.process(3), u"cast"_s);
    QCOMPARE(chip->text(), u"cast"_s);
    app.select({1, 3});
    QVERIFY(!row->isVisible());
}

void ProcessChipsTest::noBodyNoChip() {
    Seven app(0);
    QVERIFY(!app.find(u"SCR-WOOD-09.E3"_s)->isVisible());
    QVERIFY(runCommand(app.project, "create_part", R"({"name":"Plate"})"));
    QVERIFY(runCommand(app.project, "add_sketch", R"({"part":"part-1","entities":[{"id":"line-1","kind":"line","start":[0,0],"end":[40,0]}],"constraints":[]})"));
    QVERIFY(app.rows.topLevelItem(0)->childCount() > 0);
    QVERIFY(!app.rows.itemWidget(app.rows.topLevelItem(0)->child(0), 2));
    QVERIFY(!app.find(u"SCR-WOOD-09.E3"_s)->isVisible());
}

// A change must not wait for the chips of a large project.
void ProcessChipsTest::manyBodies() {
    Seven app(1);
    for (int i = 0; i < 119; ++i)
        app.add(u"print"_s);
    settleLayout();
    QElapsedTimer clock;
    clock.start();
    QVERIFY(runCommand(app.project, "set_process", R"({"bodies":["extrude-100"],"process":"cut"})"));
    settleLayout();
    qInfo("One change with 120 chips: %lld ms", clock.elapsed());
    QCOMPARE(app.chip(100)->text(), u"cut"_s);
}

QTEST_MAIN(ProcessChipsTest)
#include "process_chips_test.moc"
