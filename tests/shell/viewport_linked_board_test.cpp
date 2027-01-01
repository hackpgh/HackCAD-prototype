// A board that is linked from a KiCad file, in the window: it is marked and not edited (R-ELEC-020 TC-4), follows its file and says what
// changed (R-ELEC-021 TC-2, TC-3), and can be copied to a board that is edited here (R-ELEC-022 TC-3); DLG-ELEC-01, SCR-ELEC-04.
#include "add_board_dialog.h"
#include "board_bench.h"
#include "import_reader.h"
#include "link_chip.h"
#include "linked_banner.h"
#include "linked_boards.h"
#include "linked_panel.h"
#include "model_tree.h"

#include "../core/kicad/kicad_board.h"

#include <QElapsedTimer>
#include <QFile>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QTreeWidget>

#include <algorithm>
#include <atomic>
#include <functional>
#include <optional>

namespace {

using namespace Qt::StringLiterals;

const QString APP = QStringLiteral(HACKCAD_APP);
constexpr int LONG = 30000; ///< In ms, for a reader in its own process on a busy computer.

struct LinkBench : board_bench::Bench {
    QString asked; ///< What the picker gives.
    QElapsedTimer clock;
    std::atomic<qint64> began = -1; ///< When a file was read last, on the clock.

    LinkBench() {
        clock.start();
        mode().setAskFile([this] { return asked; });
        mode().links().setRead([this](const QString &path, const ImportProgress &progress) {
            began = clock.elapsed();
            return readBoard(path, APP, progress);
        });
    }
    ~LinkBench() { project.close(); } // the reader above ends before its clock
    LinkBench(const LinkBench &) = delete;
    LinkBench &operator=(const LinkBench &) = delete;

    QString file(const QString &name = u"pocket-arcade.kicad_pcb"_s) const { return folder.filePath(name); }
    bool write(const std::string &text, const QString &name = u"pocket-arcade.kicad_pcb"_s) const {
        QFile file(this->file(name));
        return file.open(QIODevice::WriteOnly | QIODevice::Truncate) && file.write(text.data(), static_cast<qint64>(text.size())) == static_cast<qint64>(text.size());
    }
    bool waitFor(const std::function<bool()> &is) const {
        const bool was = QTest::qWaitFor(is, LONG);
        return was && ready();
    }
    /** Links the board of the tests the way a member does. */
    bool link() {
        asked = file();
        window.tools().start(u"board"_s);
        auto *card = mode().dialog()->findChild<QAbstractButton *>(u"boardKicad"_s);
        QTest::mouseClick(card, Qt::LeftButton);
        QTest::mouseClick(mode().dialog()->findChild<QPushButton *>(u"linkBrowse"_s), Qt::LeftButton);
        return waitFor([this] { return !mode().dialog() && mode().links().all().size() == 1; });
    }
    const LinkedBoard &linked() const { return mode().links().all().first(); }
    bool rename() const { return make(u"rename_part"_s, {{u"part"_s, linked().part}, {u"name"_s, u"Controller board"_s}}) && ready(); }
    ModelTree &tree() const { return *window.findChild<ModelTree *>(); }
    QStringList chips() const {
        QStringList all;
        auto *list = tree().findChild<QTreeWidget *>(u"parts"_s);
        for (int i = 0; i < list->topLevelItemCount(); ++i)
            for (int j = 0; j < list->topLevelItem(i)->childCount(); ++j)
                if (const auto *chip = qobject_cast<LinkChip *>(list->itemWidget(list->topLevelItem(i)->child(j), 0)))
                    all << chip->text();
        return all;
    }
    QPushButton *fix(const QString &words) const {
        const auto all = mode().page().findChildren<QPushButton *>();
        const auto found = std::ranges::find_if(all, [&words](const auto *one) { return one->isVisible() && one->text() == words; });
        return found == all.end() ? nullptr : *found;
    }
    /** Whether Tab comes from the banner to the view, and not to what stands before both or after them. */
    bool isBannerBeforeView() const {
        const auto &view = window.viewport();
        const auto *at = inBanner<QPushButton>(u"linkedDismiss"_s)->nextInFocusChain();
        while (at != &view && !view.isAncestorOf(at) && at != &tree() && !tree().isAncestorOf(at))
            at = at->nextInFocusChain();
        return at != &tree() && !tree().isAncestorOf(at);
    }
    template <typename Widget> Widget *inBanner(const QString &name) const { return mode().banner().template findChild<Widget *>(name); }
    QStringList rows(const QString &name) const {
        QStringList all;
        const auto *list = mode().linkedPanel().findChild<QListWidget *>(name);
        for (int i = 0; i < list->count(); ++i)
            all << list->item(i)->text();
        return all;
    }
    QPointF placeOf(const QString &part) const { return {this->part(part)[u"x"].toDouble(), this->part(part)[u"y"].toDouble()}; }
};

class ViewportLinkedBoardTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void aLinkedBoardIsMarkedAndNotEdited();
    void theDialogSaysWhyAFileIsNotRead();
    void theBannerTellsWhatAReloadChanged();
    void aBrokenFileKeepsTheLastGoodBoard();
    void aMissingFileIsLocated();
    void aCopyIsEditedHere();
    void anOpenToolPutsAReloadOff();
};

VIEWPORT_INIT_TEST_CASE(ViewportLinkedBoardTest)

} // namespace

// TC-4 of R-ELEC-020.
void ViewportLinkedBoardTest::aLinkedBoardIsMarkedAndNotEdited() {
    LinkBench bench;
    QVERIFY(bench.write(kicad_board::pocket_arcade().text()));
    QVERIFY(bench.link());
    QVERIFY(bench.mode().isShown());
    QCOMPARE(bench.chips(), QStringList{u"Linked · KiCad"_s});
    const auto parts = bench.project.parts();
    QCOMPARE(parts.size(), 1);
    QVERIFY(std::ranges::any_of(parts.first().features, [](const auto &one) { return one.name == "Board (linked)"_L1; }));
    for (const auto &tool : {u"route"_s, u"place_part"_s})
        QCOMPARE(bench.window.tools().whyNot(tool), u"This board comes from KiCad. Change it there, or click Make a copy."_s);
    QVERIFY(bench.window.tools().whyNot(u"design_check"_s).isEmpty());
    QVERIFY(bench.mode().linkedPanel().isVisible());
    QVERIFY(!bench.panel().isVisible());
    for (const auto &name : {u"SCR-ELEC-02.E14"_s, u"SCR-ELEC-01.E10"_s}) // no jumpers on it, and nothing is promoted from or into it
        QVERIFY2(!bench.mode().page().findChild<QWidget *>(name)->isVisible(), qPrintable(name));
    const auto leftOut = bench.mode().linkedPanel().findChild<QLabel *>(u"linkedLeftOut"_s)->text();
    QCOMPARE(leftOut.split(QChar(QChar::LineSeparator)), (QStringList{u"Not taken from the file:"_s, u"One via is not cut into the 3D board."_s}));

    QVERIFY(bench.said().isEmpty());
    const auto before = bench.paper().board()[u"parts"];
    const auto at = bench.placeOf(u"U1"_s);
    QTest::keyClick(&bench.paper(), Qt::Key_J);
    QCOMPARE(bench.said(), u"This board comes from KiCad. Change it there, or click Make a copy."_s);
    QCOMPARE(bench.paper().board()[u"jumpers"].toArray().size(), 0);
    bench.drag(at, at + QPointF(12, 8));
    QCOMPARE(bench.said(), u"This board comes from KiCad. Change it there, or click Make a copy."_s);
    QVERIFY(bench.fix(u"Make a copy"_s));
    QCOMPARE(bench.paper().board()[u"parts"], before);
    QCOMPARE(bench.rows(u"linkedPartList"_s).size(), 12);
    QVERIFY(bench.rows(u"linkedPartList"_s).first().contains(u" estimated"_s));
    bench.project.undo();
    QVERIFY(bench.ready());
    QVERIFY(bench.chips().isEmpty());
    QVERIFY(bench.window.tools().whyNot(u"route"_s).isEmpty());
}

void ViewportLinkedBoardTest::theDialogSaysWhyAFileIsNotRead() {
    LinkBench bench;
    bench.asked = bench.file();
    QVERIFY(bench.write(kicad_board::pocket_arcade(7).text()));
    bench.window.tools().start(u"board"_s);
    auto *dialog = bench.mode().dialog();
    QTest::mouseClick(dialog->findChild<QAbstractButton *>(u"boardKicad"_s), Qt::LeftButton);
    auto *browse = dialog->findChild<QPushButton *>(u"linkBrowse"_s);
    auto *words = dialog->findChild<QLabel *>(u"linkWords"_s), *reason = dialog->findChild<QLabel *>(u"linkReason"_s);
    auto *advice = dialog->findChild<QLabel *>(u"linkAdvice"_s);
    QTest::mouseClick(browse, Qt::LeftButton);
    QVERIFY(bench.waitFor([&] { return reason->isVisible() && !bench.mode().links().isBusy(); }));
    const auto said = [&] { return words->text() + u' ' + reason->text() + u' ' + advice->text(); };
    QVERIFY2(said().contains(u"This file was saved by KiCad 7. HackCAD reads KiCad 9 and 10."_s), qPrintable(said()));
    QVERIFY2(said().contains(u"In KiCad, choose File ▸ Export ▸ STEP and link that file."_s), qPrintable(said()));
    QCOMPARE(browse->text(), u"Choose another file"_s);
    QCOMPARE(bench.boards(), 0);

    const auto whole = kicad_board::pocket_arcade().text();
    QVERIFY(bench.write(whole.substr(0, whole.size() / 2)));
    QTest::mouseClick(browse, Qt::LeftButton);
    QVERIFY(bench.waitFor([&] { return said().contains(u"HackCAD couldn't read a board in this file."_s); }));
    QVERIFY2(said().contains(u"It was not saved completely."_s), qPrintable(said()));
    QCOMPARE(bench.boards(), 0);

    bench.asked.clear(); // the picker is cancelled
    QTest::mouseClick(browse, Qt::LeftButton);
    QVERIFY(bench.mode().dialog());
    bench.asked = bench.file();
    QVERIFY(bench.write(whole));
    QTest::mouseClick(browse, Qt::LeftButton);
    QVERIFY(bench.waitFor([&] { return !bench.mode().dialog(); }));
    QCOMPARE(bench.boards(), 1);
}

// The first half of TC-3 of R-ELEC-021.
void ViewportLinkedBoardTest::theBannerTellsWhatAReloadChanged() {
    LinkBench bench;
    auto board = kicad_board::pocket_arcade();
    QVERIFY(bench.write(board.text()));
    QVERIFY(bench.link() && bench.rename());
    QVERIFY(bench.mode().banner().said().isEmpty());
    board.tracks.front().x2 += 1;
    QVERIFY(bench.write(board.text()));
    QVERIFY(bench.waitFor([&] { return !bench.mode().banner().said().isEmpty(); }));
    QCOMPARE(bench.mode().banner().said(), u"Controller board reloaded from KiCad: no part and no hole changed."_s);
    QVERIFY(bench.isBannerBeforeView());
    QTest::mouseClick(bench.inBanner<QPushButton>(u"linkedDismiss"_s), Qt::LeftButton);
    const auto was = bench.placeOf(u"J1"_s);
    board.part("J1").x += 4;
    board.part("SW1").y += 3;
    bench.began = -1;
    QVERIFY(bench.write(board.text()));
    const auto written = bench.clock.elapsed();
    QVERIFY(bench.waitFor([&] { return !bench.mode().banner().said().isEmpty(); }));
    qInfo("the reload began after %lld ms, and was done after %lld ms", static_cast<long long>(bench.began - written), static_cast<long long>(bench.clock.elapsed() - written));
    QVERIFY(bench.began >= 0 && bench.began - written <= 2000);
    QCOMPARE(bench.mode().banner().said(), u"Controller board reloaded from KiCad: 2 parts moved."_s);
    QCOMPARE(bench.placeOf(u"J1"_s), was + QPointF(4, 0));
    QTest::mouseClick(bench.inBanner<QPushButton>(u"linkedChanges"_s), Qt::LeftButton);
    QVERIFY(bench.ready());
    auto rows = bench.rows(u"linkedChangeList"_s);
    rows.sort();
    QCOMPARE(rows, (QStringList{u"Moved · SW1"_s, u"Moved · connector J1"_s}));
    QTest::mouseClick(bench.inBanner<QPushButton>(u"linkedDismiss"_s), Qt::LeftButton);
    QVERIFY(!bench.mode().banner().isVisible());

    // The same content again is no reload, and neither is an undo.
    QVERIFY(bench.write(board.text()));
    QTest::qWait(1500);
    QVERIFY(bench.ready());
    QVERIFY(!bench.mode().banner().isVisible());
    bench.project.undo();
    QVERIFY(bench.ready());
    QCOMPARE(bench.placeOf(u"J1"_s), was);
    QCOMPARE(bench.linked().state, LinkState::Newer);
}

// The end of TC-2 of R-ELEC-021.
void ViewportLinkedBoardTest::aBrokenFileKeepsTheLastGoodBoard() {
    LinkBench bench;
    auto board = kicad_board::pocket_arcade();
    QVERIFY(bench.write(board.text()));
    QVERIFY(bench.link());
    const auto before = bench.paper().board()[u"parts"];
    board.part("J1").x += 4;
    const auto text = board.text();
    QVERIFY(bench.write(text.substr(0, text.size() / 2)));
    QVERIFY(bench.waitFor([&] { return bench.linked().state == LinkState::Unreadable; }));
    QCOMPARE(bench.mode().banner().said(), u"The KiCad file changed but can't be read. Still showing the last good version."_s);
    QVERIFY(bench.inBanner<QPushButton>(u"linkedRetry"_s)->isVisible());
    QCOMPARE(bench.paper().board()[u"parts"], before);
    QVERIFY(bench.write(text));
    QVERIFY(bench.waitFor([&] { return bench.linked().state == LinkState::UpToDate; }));
    QCOMPARE(bench.mode().banner().said(), u"pocket-arcade reloaded from KiCad: 1 part moved."_s);
}

// The second half of TC-3 of R-ELEC-021.
void ViewportLinkedBoardTest::aMissingFileIsLocated() {
    LinkBench bench;
    const auto board = kicad_board::pocket_arcade();
    QVERIFY(bench.write(board.text()));
    QVERIFY(bench.link());
    QVERIFY(QFile::remove(bench.file()));
    QVERIFY(bench.waitFor([&] { return bench.linked().state == LinkState::Missing; }));
    QVERIFY2(bench.mode().banner().said().startsWith(u"Can't find pocket-arcade.kicad_pcb. Showing the version from "_s), qPrintable(bench.mode().banner().said()));
    QCOMPARE(bench.paper().board()[u"parts"].toArray().size(), 12);
    QVERIFY(bench.write(board.text(), u"moved.kicad_pcb"_s));
    bench.asked = bench.file(u"moved.kicad_pcb"_s);
    QTest::mouseClick(bench.inBanner<QPushButton>(u"linkedLocate"_s), Qt::LeftButton);
    QVERIFY(bench.waitFor([&] { return bench.linked().state == LinkState::UpToDate; }));
    QVERIFY(!bench.mode().banner().isVisible());
    QCOMPARE(bench.linked().file, u"moved.kicad_pcb"_s);

    // The place is kept with the project.
    const auto path = bench.folder.filePath(u"arcade.hackcad"_s);
    QVERIFY(bench.project.save(path) && bench.project.open(path));
    QVERIFY(bench.waitFor([&] { return !bench.mode().links().isBusy(); }));
    QCOMPARE(bench.linked().state, LinkState::UpToDate);
}

// TC-3 of R-ELEC-022.
void ViewportLinkedBoardTest::aCopyIsEditedHere() {
    LinkBench bench;
    QVERIFY(bench.write(kicad_board::pocket_arcade().text()));
    QVERIFY(bench.link() && bench.rename());
    const auto copy = [&bench] {
        const auto all = bench.mode().linkedPanel().findChildren<QPushButton *>();
        for (auto *one : all)
            if (one->text() == "Make a copy"_L1)
                QTest::mouseClick(one, Qt::LeftButton);
    };
    copy();
    QCOMPARE(bench.said(), u"The copy can be edited here and will no longer follow KiCad."_s);
    QTest::mouseClick(bench.fix(u"Cancel"_s), Qt::LeftButton);
    QVERIFY(bench.ready());
    QVERIFY(bench.said().isEmpty());
    QCOMPARE(bench.boards(), 1);

    copy();
    QTest::mouseClick(bench.fix(u"Make a copy"_s), Qt::LeftButton);
    QVERIFY(bench.ready());
    QCOMPARE(bench.boards(), 2);
    const auto *tree = bench.tree().findChild<QTreeWidget *>(u"parts"_s);
    QVERIFY(tree->currentItem());
    QCOMPARE(tree->currentItem()->text(0), u"Controller board (copy)"_s);
    QVERIFY(tree->currentItem()->isSelected());
    QCOMPARE(bench.chips().size(), 1); // that of the linked one
    QVERIFY(bench.window.tools().whyNot(u"route"_s).isEmpty());
    QVERIFY(bench.panel().isVisible());
    QVERIFY(!bench.mode().linkedPanel().isVisible());
    const auto at = bench.placeOf(u"U1"_s);
    bench.drag(at, at + QPointF(10, 0));
    QVERIFY(bench.placeOf(u"U1"_s) != at);
}

// A sketch takes back its own steps when it is cancelled, so the reload waits until it is closed.
void ViewportLinkedBoardTest::anOpenToolPutsAReloadOff() {
    LinkBench bench;
    auto board = kicad_board::pocket_arcade();
    QVERIFY(bench.write(board.text()));
    QVERIFY(bench.link());
    bench.window.tools().start(u"sketch"_s);
    QCOMPARE(bench.window.tools().active(), u"sketch"_s);
    board.part("J1").x += 4;
    bench.began = -1;
    QVERIFY(bench.write(board.text()));
    QVERIFY(QTest::qWaitFor([&] { return bench.began >= 0; }, LONG));
    QTest::qWait(1500);
    QVERIFY(bench.linked().changes.isEmpty());
    bench.window.tools().endActive();
    QVERIFY(bench.waitFor([&] { return !bench.linked().changes.isEmpty(); }));
    QCOMPARE(bench.linked().state, LinkState::UpToDate);
}

QTEST_MAIN(ViewportLinkedBoardTest)
#include "viewport_linked_board_test.moc"
