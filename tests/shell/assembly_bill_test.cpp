// The parts of the assembly by process: the chips above its tree, and the bill of materials with its pages and files (SCR-ASM-01.E6,
// SCR-ASM-03, R-ASM-010).
#include "assembly_fixture.h"
#include "assembly_tree.h"
#include "bill_dialog.h"
#include "bill_pages.h"
#include "pdf_reader.h"
#include "settings.h"

#include <QImage>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QRadioButton>
#include <QSignalSpy>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QToolButton>

namespace {

struct Sorted : Assembled {
    QTemporaryDir folder;
    QString asked;                     ///< The name that a file was suggested.
    QList<QList<PaperPage>> printed;
    std::unique_ptr<Settings> settings = std::make_unique<Settings>(folder.filePath(u"settings.json"_s));

    // Plate is printed and Post is bought.
    Sorted() {
        run("set_process", R"({"bodies":["extrude-1"],"process":"print"})");
        run("set_process", R"({"bodies":["extrude-2"],"process":"bought"})");
    }
    QToolButton &chip(const char *process) { return field<QToolButton>((QByteArray("process-") + process).constData()); }
    QLabel &count() { return field<QLabel>("processCount"); }
    BillDialog::Work work_() {
        const auto ask = [this](QWidget &, const QString &suggested) {
            asked = suggested;
            return folder.filePath(QFileInfo(suggested).fileName());
        };
        return {.askPdf = ask, .askTable = ask, .print = [this](QWidget &, const QList<PaperPage> &pages, const QString &) {
                    printed << pages;
                    return true;
                }};
    }
    static QStringList rowsOf(const QTableWidget *table) {
        QStringList rows;
        for (int row = 0; table && row < table->rowCount(); ++row) {
            QStringList cells;
            for (int column = 0; column < table->columnCount(); ++column)
                cells << table->item(row, column)->text();
            rows << cells.join(u'|');
        }
        return rows;
    }
    QByteArray file(const QString &ending) {
        for (const auto &name : QDir(folder.path()).entryList({u"*."_s + ending}, QDir::Files)) {
            QFile file(folder.filePath(name));
            if (file.open(QIODevice::ReadOnly))
                return file.readAll();
        }
        return {};
    }
};

QJsonObject listOf(int count, const QString &process) {
    QJsonArray rows;
    const QStringList all{u"print"_s, u"cut"_s, u"laser"_s, u"cnc"_s, u"cast"_s, u"bought"_s};
    for (const auto &one : all)
        for (int i = 0; i < count; ++i)
            if (process.isEmpty() ? i % all.size() == all.indexOf(one) : one == process)
                rows << QJsonObject{{u"process"_s, one}, {u"name"_s, u"Part %1"_s.arg(i + 1)}, {u"count"_s, 2}, {u"shown"_s, u"600 mm"_s}, {u"length"_s, 600}, {u"material"_s, u"Oak"_s}};
    return {{u"rows"_s, rows}, {u"cuts"_s, QJsonArray{QJsonObject{{u"stock"_s, u"x"_s}, {u"name"_s, u"2040 rail"_s}, {u"shown"_s, u"600 mm"_s}, {u"count"_s, 4}}}}};
}

pdf::File paperOf(const QJsonObject &list, bool onLetter) { return pdf::File(pagesToPdf(BillPages::pages(BillPages::groups(list), {}, u"slider"_s, onLetter), u"slider"_s)); }

} // namespace

class AssemblyBillTest : public QObject {
    Q_OBJECT
private slots:
    void listsOnlySomeProcesses() { // R-ASM-010 TC-4: C9; SCR-ASM-01 E6
        Sorted app;
        for (int i = 0; i < 6; ++i)
            app.put(2, 100, i * 30);
        app.run("create_assembly", R"({"name":"Frame","instances":["inst-1","inst-2","inst-3","inst-4","inst-5","inst-6"]})");
        for (int i = 0; i < 6; ++i)
            app.put(2, 200, i * 30);
        for (int i = 0; i < 19; ++i)
            app.put(1, 300, i * 60);
        QTRY_VERIFY(app.chip("bought").isVisible());
        QVERIFY(!app.count().isVisible());
        QCOMPARE(app.field<QWidget>("SCR-ASM-01.E6").findChildren<QToolButton *>().size(), 2); // only what is in use
        const auto plate = app.work.list().in({}).constLast()->id;
        app.work.choose({plate});
        const auto view = app.view.camera();
        const auto changes = app.project.undoStep();
        QSignalSpy drawn(&app.work, &AssemblyWork::drawn);

        app.chip("bought").click();
        QCOMPARE(app.count().text(), u"Showing 12 of 31"_s);
        QVERIFY(app.count().isVisible());
        QCOMPARE(app.texts(), (QStringList{u"Frame · 6 of 6 parts"_s, u"Post × 6"_s}));
        QVERIFY(app.rows().topLevelItem(0)->isExpanded());
        QCOMPARE(app.rows().topLevelItem(0)->child(0)->text(0), u"Post × 6"_s);

        app.chip("print").click();
        QCOMPARE(app.count().text(), u"Showing 31 of 31"_s);
        QCOMPARE(app.texts().size(), 3);
        app.chip("bought").click();
        QCOMPARE(app.count().text(), u"Showing 19 of 31"_s);
        QCOMPARE(app.texts(), QStringList{u"Plate × 19"_s});

        QCOMPARE(app.work.chosen(), QStringList{plate});
        QCOMPARE(app.view.camera(), view);
        QCOMPARE(drawn.size(), 0);
        QCOMPARE(app.project.undoStep()->command, changes->command);

        app.run("set_process", R"({"bodies":["extrude-2"],"process":"print"})"); // the parts come in as soon as they match
        QCOMPARE(app.count().text(), u"Showing 31 of 31"_s);
        app.run("set_process", R"({"bodies":["extrude-1","extrude-2"],"process":"cut"})"); // and the filter goes with its last part
        QVERIFY(!app.count().isVisible());
        QCOMPARE(app.texts().size(), 3);
    }

    void countsWhatIsPlaced() { // R-ASM-010 C1, C7; SCR-ASM-03 E1, E2, E5, A1
        Sorted app;
        app.gantry(); // two plates and a post, two of them in a sub-assembly
        BillDialog dialog(app.project, *app.settings, app.work_(), &app.window);
        dialog.show();
        QTRY_VERIFY(!dialog.isReading());
        auto *print = dialog.findChild<QTableWidget *>(u"bill-print"_s);
        QCOMPARE(Sorted::rowsOf(print).size(), 1);
        QVERIFY2(Sorted::rowsOf(print).first().startsWith(u"2|Plate|40 × 40 × 10 mm|"_s), qPrintable(Sorted::rowsOf(print).first()));
        QVERIFY(Sorted::rowsOf(dialog.findChild<QTableWidget *>(u"bill-bought"_s)).first().startsWith(u"1|Post|"_s));
        QVERIFY(!dialog.findChild<QTableWidget *>(u"bill-laser"_s));
        QCOMPARE(print->accessibleName(), u"Print"_s);
        QCOMPARE(print->horizontalHeaderItem(4)->text(), u"Supplier part"_s);
        QCOMPARE(dialog.findChild<QLabel *>(u"billPages"_s)->text(), u"Prints on 1 page"_s);

        dialog.findChild<QPushButton *>(u"printBill"_s)->click();
        QCOMPARE(app.printed.size(), 1);
        dialog.findChild<QPushButton *>(u"saveBill"_s)->click();
        QVERIFY(app.asked.contains(u"bill of materials"_s));
        const pdf::File paper(app.file(u"pdf"_s));
        QCOMPARE(paper.pages.size(), 1);
        QVERIFY(paper.pages.first().words.contains(u"Plate"_s));
        dialog.findChild<QPushButton *>(u"tableBill"_s)->click();
        QTRY_VERIFY(!app.file(u"csv"_s).isEmpty());
        QCOMPARE(app.file(u"csv"_s).trimmed().split('\n').size(), 3); // the header and two rows
        QVERIFY(dialog.isVisible());

        app.put(1, 0, 300); // it follows the project
        QTRY_VERIFY(!dialog.isReading() && Sorted::rowsOf(dialog.findChildren<QTableWidget *>(u"bill-print"_s).constLast()).first().startsWith(u"3|"_s));
    }

    void saysWhatIsLeftOut() { // R-ASM-010 C2; SCR-ASM-03 S2, I1
        Sorted app;
        app.put(1, 0, 0);
        app.action("assembly-bom").trigger();
        auto *dialog = app.window.findChild<BillDialog *>();
        QVERIFY(dialog);
        QTRY_VERIFY(!dialog->isReading());
        QCOMPARE(dialog->findChild<QLabel *>(u"billNote"_s)->text(), u"Not counted, as it is not placed in the assembly: Post"_s);
        app.run("set_process", R"({"bodies":["extrude-1"],"process":"ref"})");
        QTRY_VERIFY(!dialog->isReading() && dialog->findChild<QLabel *>(u"billEmpty"_s));
        QCOMPARE(dialog->findChild<QLabel *>(u"billEmpty"_s)->text(), u"Reference parts are never listed. Add a part to make or buy."_s);
        QVERIFY(!dialog->findChild<QPushButton *>(u"printBill"_s)->isEnabled());
    }

    void listsTheWires() { // R-ELEC-031 C6; SCR-ASM-03 E4, S3: in the window, printed, as a PDF and as a table, once each
        Sorted app;
        app.run("add_electronic_part", R"({"library":"thing","prefix":"X","pins":[{"number":"1"},{"number":"2"}]})");
        app.run("add_electronic_part", R"({"library":"thing","prefix":"X","pins":[{"number":"1"},{"number":"2"}]})");
        app.run("connect_wire", R"({"from":"X1.1","to":"X2.1"})");
        app.run("set_wire_length", R"({"from":"X1.1","to":"X2.1","length":420})");
        app.run("connect_wire", R"({"from":"X1.2","to":"X2.2"})");
        BillDialog dialog(app.project, *app.settings, app.work_(), &app.window);
        dialog.show();
        QTRY_VERIFY(!dialog.isReading());
        const auto rows = Sorted::rowsOf(dialog.findChild<QTableWidget *>(u"bill-SCR-ASM-03.E4"_s));
        QCOMPARE(rows.size(), 2);
        QVERIFY2(rows.filter(QRegularExpression(u"^1\\|\\w+ wire\\|470 mm\\|10%$"_s)).size() == 1, qPrintable(rows.join(u'\n')));
        QVERIFY2(rows.filter(QRegularExpression(u"^1\\|\\w+ wire\\|Not known\\|$"_s)).size() == 1, qPrintable(rows.join(u'\n')));
        const auto note = u"Wires without a length, as a pin is not in the model: 1"_s;
        QCOMPARE(dialog.findChild<QLabel *>(u"billNote"_s)->text(), note);

        dialog.findChild<QPushButton *>(u"printBill"_s)->click();
        dialog.findChild<QPushButton *>(u"saveBill"_s)->click();
        const pdf::File printed(pagesToPdf(app.printed.constFirst(), {})), saved(app.file(u"pdf"_s));
        for (const auto *paper : {&printed, &saved}) {
            const auto &words = paper->pages.first().words;
            QCOMPARE(words.filter(QRegularExpression(u"^\\w+ wire$"_s)).size(), 2);
            QCOMPARE(words.count(u"470 mm"_s), 1);
            QVERIFY2(words.contains(note), qPrintable(words.join(u'|')));
        }
        dialog.findChild<QPushButton *>(u"tableBill"_s)->click();
        QTRY_VERIFY(!app.file(u"csv"_s).isEmpty());
        QCOMPARE(app.file(u"csv"_s).count(" wire,"), 2);
        QCOMPARE(app.file(u"csv"_s).count("470 mm"), 1);
    }

    void saysWhichWiresCountOnce() { // SCR-ASM-03 S3
        const QJsonObject list{{u"wiredOnce"_s, QJsonArray{u"Lamp"_s}}};
        QCOMPARE(BillPages::notes(list), QStringList{u"Placed more than once, with wires counted for one: Lamp"_s});
    }

    void fitsOnOnePage_data() {
        QTest::addColumn<bool>("onLetter");
        QTest::newRow("Letter") << true;
        QTest::newRow("A4") << false;
    }
    void fitsOnOnePage() { // R-ASM-010 TC-3: C5
        QFETCH(const bool, onLetter);
        const auto paper = paperOf(listOf(35, {}), onLetter);
        QCOMPARE(paper.pages.size(), 1);
        const auto &words = paper.pages.first().words;
        for (const auto *head : {"Print", "Cut", "Laser", "CNC", "Cast", "Buy", "Cut list", "2040 rail", "Bill of materials · Page 1 of 1"})
            QVERIFY2(words.contains(QString::fromUtf8(head)), head);
        for (int i = 1; i <= 35; ++i)
            QVERIFY(words.contains(u"Part %1"_s.arg(i)));

        QImage image(10, 10, QImage::Format_ARGB32);
        QPainter painter(&image);
        BillPages::pages(BillPages::groups(listOf(35, {})), {}, u"slider"_s, onLetter).first().draw(painter, 100);
        QVERIFY(painter.font().pixelSize() / 100.0 >= 9 * pdf::MM); // the parts are the last that is written
    }

    void repeatsTheHeading() { // R-ASM-010 TC-3: C6
        const auto paper = paperOf(listOf(80, u"cut"_s), true);
        QVERIFY2(paper.pages.size() == 2, qPrintable(paper.pages.first().words.join(u'|')));
        for (const auto &page : paper.pages)
            QCOMPARE(page.words.count(u"Cut"_s), 1);
        QCOMPARE(paper.pages[0].words.filter(QRegularExpression(u"^Part "_s)).size() + paper.pages[1].words.filter(QRegularExpression(u"^Part "_s)).size(), 80);
    }

    void keepsLongNames() {
        auto list = listOf(1, u"bought"_s);
        auto row = list[u"rows"_s].toArray().first().toObject();
        row[u"name"_s] = u"Socket head cap screw with a flange for the carriage of the camera slider"_s;
        row[u"buy"_s] = QJsonObject{};
        list[u"rows"_s] = QJsonArray{row, QJsonObject{{u"process"_s, u"bought"_s}, {u"name"_s, u"GT2 belt"_s}, {u"count"_s, 1}, {u"shown"_s, u"1380 mm"_s}, {u"buy"_s, QJsonObject{{u"shown"_s, u"1450 mm"_s}, {u"spare"_s, 5}}}}};
        const auto words = paperOf(list, true).pages.first().words;
        QVERIFY2(words.join(u' ').contains(u"flange"_s) && words.join(u' ').contains(u"slider"_s), qPrintable(words.join(u'|')));
        QVERIFY(words.contains(u"Cables and belts"_s) && words.contains(u"1450 mm"_s) && words.contains(u"5%"_s) && !words.contains(u"1380 mm"_s));
    }

    void listsCablesAndTheirChains() { // R-ELEC-037.C7: with the length to buy, or that it is not known
        auto list = listOf(1, u"bought"_s);
        list[u"cables"_s] = QJsonArray{QJsonObject{{u"name"_s, u"Display cable"_s}, {u"length"_s, 440}, {u"shown"_s, u"440 mm"_s}, {u"spare"_s, 10}},
                                       QJsonObject{{u"name"_s, u"Pump cable"_s}, {u"length"_s, 0}, {u"shown"_s, QString()}, {u"spare"_s, 10}}};
        list[u"chains"_s] = QJsonArray{QJsonObject{{u"joint"_s, u"Carriage on Rail"_s}, {u"links"_s, 33}, {u"radius"_s, 18}, {u"length"_s, 330}, {u"shown"_s, u"330 mm"_s}}};
        const auto groups = BillPages::groups(list);
        const auto &rows = groups.last().table.rows;
        QCOMPARE(rows.size(), 3);
        QCOMPARE(rows[0], (QStringList{u"1"_s, u"Display cable"_s, u"440 mm"_s, u"10%"_s}));
        QCOMPARE(rows[1], (QStringList{u"1"_s, u"Pump cable"_s, u"Not known"_s, QString()}));
        QCOMPARE(rows[2], (QStringList{u"1"_s, u"Cable chain for Carriage on Rail, 33 links"_s, u"330 mm"_s, QString()}));
    }
};

QTEST_MAIN(AssemblyBillTest)
#include "assembly_bill_test.moc"
