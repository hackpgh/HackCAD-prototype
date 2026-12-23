// Batch export of the variants (DLG-PARAM-04): R-PRM-016 TC-1, TC-3 and TC-4.
#include "batch_export_dialog.h"
#include "dialogs.h"
#include "export_mode.h"
#include "settings.h"
#include "start_window.h"
#include "tool_register.h"
#include "variant_bins.h"
#include "waiting.h"

#include <QAbstractButton>
#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMutex>
#include <QMutexLocker>
#include <QPushButton>
#include <QRadioButton>
#include <QTabBar>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>
#include <optional>

namespace {

using Qt::StringLiterals::operator""_s;

const QString PATTERN = u"bin-{units_x}x{units_y}x{units_h}"_s;

QByteArray contentsOf(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

// The bins with their baseplate, saved, in a window whose exports write into a folder of the test.
struct Batch {
    QTemporaryDir folder;
    Project project;
    Settings settings{QDir(folder.path()).filePath(u"settings.json"_s)};
    std::unique_ptr<StartWindow> window;
    QMutex mutex;
    QList<QPair<QStringList, double>> made; // the bodies of each export, and the width of the widest, in mm

    explicit Batch(BinsWith with) {
        settings.setProfileFolder(QDir(folder.path()).filePath(u"profile"_s));
        settings.setShowsGrid(false);
        project.create(u"print3d"_s);
        if (!makeBins(project, with))
            qWarning("The bins of the test were not made");
        QDir(folder.path()).mkdir(u"out"_s);
        if (!project.save(QDir(folder.path()).filePath(u"bit-bins.hackcad"_s)))
            qWarning("The project of the test was not saved");
        window = std::make_unique<StartWindow>(project, settings);
        window->resize(1440, 900);
        window->show();
        auto work = ExportDialog::systemWork();
        work.make = [this](const std::shared_ptr<hc_export> &taken, const std::atomic<bool> &stop) {
            auto report = makeExport(taken, stop);
            QStringList names;
            double widest = 0;
            for (const auto &body : report.bodies) {
                names << body.name;
                if (body.mesh)
                    widest = std::max(widest, body.mesh->bounds.high.x - body.mesh->bounds.low.x);
            }
            const QMutexLocker lock(&mutex);
            made << QPair{names, widest};
            return report;
        };
        work.askFolder = [this](QWidget &, const QString &) { return out(); };
        work.showFolder = [](const QString &) {};
        window->findChild<ExportMode *>()->setWork(work);
    }
    QString out(const QString &name = {}) const { return QDir(folder.path()).filePath(name.isEmpty() ? u"out"_s : u"out/"_s + name); }
    QStringList files() const { return QDir(out()).entryList(QDir::Files | QDir::Hidden, QDir::Name); }
    // The table, its values and its parameters as the core has them, for they must not change.
    QByteArray state() const { return project.query(u"variants"_s).value_or(QByteArray()) + project.query(u"parameters"_s).value_or(QByteArray()); }
    // Opens the dialog by the link on the Variants tab.
    bool withDialog(const std::function<void(BatchExportDialog &)> &act) const {
        window->tools().start(u"parameters"_s);
        window->findChild<QTabBar *>(u"SCR-PARAM-01.E8"_s)->setCurrentIndex(1);
        settleLayout();
        auto *link = window->findChild<QLabel *>(u"SCR-PARAM-03.E6"_s);
        if (!link)
            return false;
        return windowHasKeys(*window) && dialogCame<BatchExportDialog>([link] { emit link->linkActivated(u"batch"_s); },
                                                                       [&](BatchExportDialog &dialog) {
                                                                           QVERIFY(windowHasKeys(dialog));
                                                                           act(dialog);
                                                                       });
    }
};

template <typename Widget = QWidget> Widget &in(const QWidget &dialog, const QString &name) {
    auto *found = dialog.findChild<Widget *>(name);
    if (!found)
        qFatal("There is no %s", qPrintable(name));
    return *found;
}
QStringList listed(const QWidget &dialog) {
    QStringList names;
    const auto &list = in<QListWidget>(dialog, u"DLG-PARAM-04.E5"_s);
    for (int i = 0; i < list.count(); ++i)
        names << list.item(i)->text();
    return names;
}
QString message(const QWidget &dialog) { return in<QLabel>(dialog, u"batchMessage"_s).isVisibleTo(&dialog) ? in<QLabel>(dialog, u"batchMessage"_s).text() : QString(); }
QPushButton &exportButton(const QWidget &dialog) { return in<QPushButton>(dialog, u"DLG-PARAM-04.E7"_s); }
void typeName(const QWidget &dialog, const QString &text) {
    auto &name = in<QLineEdit>(dialog, u"DLG-PARAM-04.E3"_s);
    name.setFocus();
    name.selectAll();
    QTest::keyClicks(&name, text);
}
void chooseFolder(const QWidget &dialog, const QString &folder) { in<QLineEdit>(dialog, u"batchFolder"_s).setText(QDir::toNativeSeparators(folder)); }
bool finished(const BatchExportDialog &dialog) { return QTest::qWaitFor([&] { return dialog.isFinished(); }, 60000); }

class BatchExportTest : public QObject {
    Q_OBJECT
private slots:
    // R-PRM-016 TC-1: the five files of SRC-25 step 14, each variant built with its values, and the project as it was.
    void fiveFiles() {
        Batch batch({.baseplate = true});
        const auto before = batch.state();
        QVERIFY(batch.withDialog([&](BatchExportDialog &dialog) {
            in<QRadioButton>(dialog, u"batch3mf"_s).click();
            typeName(dialog, PATTERN);
            auto &include = in<QCheckBox>(dialog, u"include:part-2"_s);
            QVERIFY(!include.isChecked());
            include.click();
            auto &plate = in<QLineEdit>(dialog, u"includeName:part-2"_s);
            plate.setText(u"baseplate-{plate_x}x{plate_y}"_s);
            QCOMPARE(listed(dialog), (QStringList{u"bin-1x1x3.3mf"_s, u"bin-2x1x3.3mf"_s, u"bin-3x1x6.3mf"_s, u"bin-3x2x6.3mf"_s, u"baseplate-3x2.3mf"_s}));
            QCOMPARE(exportButton(dialog).text(), u"Export 5 files"_s);
            QVERIFY(exportButton(dialog).isEnabled());
            chooseFolder(dialog, batch.out());
            exportButton(dialog).click();
            QVERIFY(finished(dialog));
            QVERIFY2(dialog.outcome().contains(u"5 files written"_s), qPrintable(dialog.outcome()));
        }));
        QCOMPARE(batch.files(), (QStringList{u"baseplate-3x2.3mf"_s, u"bin-1x1x3.3mf"_s, u"bin-2x1x3.3mf"_s, u"bin-3x1x6.3mf"_s, u"bin-3x2x6.3mf"_s}));
        QCOMPARE(batch.made.size(), 5);
        QCOMPARE(batch.made[2].second, 125.5); // Drivers: 3 by 1
        QCOMPARE(batch.state(), before);
        QCOMPARE(batch.settings.lastExport(batch.project.path())->format, u"3mf"_s);
    }

    // R-PRM-016 TC-3: an unknown name, and names that two variants share, stop the export with the reason.
    void namesThatCannotWork() {
        Batch batch({});
        QVERIFY(batch.withDialog([&](BatchExportDialog &dialog) {
            typeName(dialog, u"bin-{units_w}"_s);
            QCOMPARE(message(dialog), u"There is no parameter called units_w"_s);
            QVERIFY(!exportButton(dialog).isEnabled());
            typeName(dialog, u"bin-"_s);
            in<QAbstractButton>(dialog, u"insert:units_h"_s).click();
            QCOMPARE(in<QLineEdit>(dialog, u"DLG-PARAM-04.E3"_s).text(), u"bin-{units_h}"_s);
            QVERIFY2(message(dialog).contains(u"Screws and Bits would overwrite each other"_s), qPrintable(message(dialog)));
            QVERIFY2(message(dialog).contains(u"Drivers and Tools would overwrite each other"_s), qPrintable(message(dialog)));
            QVERIFY(!exportButton(dialog).isEnabled());
            const auto &list = in<QListWidget>(dialog, u"DLG-PARAM-04.E5"_s);
            QVERIFY(dialog.isRed(0) && dialog.isRed(1) && dialog.isRed(2) && dialog.isRed(3));
            QCOMPARE(list.count(), 4);
        }));
        QVERIFY(batch.files().isEmpty());
    }

    // R-PRM-016 TC-4: files that exist are replaced only after a question; a variant that fails is left out and named.
    void oneFailsAndFilesExist() {
        Batch batch({.wall = true, .fifth = true});
        QFile old(batch.out(u"bin-2x1x3.stl"_s));
        QVERIFY(old.open(QIODevice::WriteOnly) && old.write("old") == 3);
        old.close();
        const auto start = [&](BatchExportDialog &dialog) {
            in<QRadioButton>(dialog, u"batchStl"_s).click();
            typeName(dialog, PATTERN);
            chooseFolder(dialog, batch.out());
            exportButton(dialog).click();
            QVERIFY(QTest::qWaitFor([&] { return in<QLabel>(dialog, u"batchQuestion"_s).isVisible(); }, 5000));
            QCOMPARE(in<QLabel>(dialog, u"batchQuestion"_s).text(), u"1 of these files exists already"_s);
        };
        QVERIFY(batch.withDialog([&](BatchExportDialog &dialog) {
            start(dialog);
            in<QPushButton>(dialog, u"batchKeep"_s).click();
            QVERIFY(!in<QLabel>(dialog, u"batchQuestion"_s).isVisible());
            QVERIFY(exportButton(dialog).isEnabled());
        }));
        QCOMPARE(batch.files(), QStringList{u"bin-2x1x3.stl"_s});
        QCOMPARE(contentsOf(batch.out(u"bin-2x1x3.stl"_s)), QByteArray("old"));
        QVERIFY(batch.withDialog([&](BatchExportDialog &dialog) {
            start(dialog);
            in<QPushButton>(dialog, u"batchReplace"_s).click();
            QVERIFY(finished(dialog));
            QVERIFY2(dialog.outcome().contains(u"4 files written"_s), qPrintable(dialog.outcome()));
            QVERIFY2(dialog.outcome().contains(u"Thick"_s), qPrintable(dialog.outcome()));
            QCOMPARE(dialog.failed().size(), 1);
            QVERIFY(dialog.failed().constFirst().startsWith(u"Thick: "_s));
            QVERIFY(dialog.failed().constFirst().size() > 8); // with its reason
        }));
        QCOMPARE(batch.files(), (QStringList{u"bin-1x1x3.stl"_s, u"bin-2x1x3.stl"_s, u"bin-3x1x6.stl"_s, u"bin-3x2x6.stl"_s}));
        QVERIFY(contentsOf(batch.out(u"bin-2x1x3.stl"_s)) != QByteArray("old"));
    }

    // DLG-PARAM-04 I2: Cancel while it works keeps the files already written, says which, and leaves no part of a file.
    void cancelKeepsWhatIsWritten() {
        Batch batch({});
        QVERIFY(batch.withDialog([&](BatchExportDialog &dialog) {
            in<QRadioButton>(dialog, u"batchStl"_s).click();
            typeName(dialog, PATTERN);
            chooseFolder(dialog, batch.out());
            dialog.stopAfter(2); // as a click on Cancel while the third is made
            exportButton(dialog).click();
            QVERIFY(finished(dialog));
            QVERIFY2(dialog.outcome().contains(u"bin-1x1x3.stl"_s) && dialog.outcome().contains(u"bin-2x1x3.stl"_s), qPrintable(dialog.outcome()));
        }));
        QCOMPARE(batch.files(), (QStringList{u"bin-1x1x3.stl"_s, u"bin-2x1x3.stl"_s}));
    }
};

} // namespace

QTEST_MAIN(BatchExportTest)
#include "batch_export_test.moc"
