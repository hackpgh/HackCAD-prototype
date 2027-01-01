// The sample gallery on the start screen (SCR-LIB-03) and publishing a sample (DLG-LIB-02): R-LIB-011 TC-2, TC-3.
#include "left_behind.h"
#include "library_space.h"
#include "sample_gallery.h"
#include "sample_publish_dialog.h"
#include "start_screen.h"
#include "start_window.h"

#include <hackcad/hc_api.h>

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>

namespace {

using Qt::StringLiterals::operator""_s;
using Qt::StringLiterals::operator""_L1;

QByteArray json(const QJsonObject &object) { return QJsonDocument(object).toJson(QJsonDocument::Compact); }

// Publishes a project of a type with one part to a space as `who`; the state it is in, or the reason it was refused.
QString publish(const QString &space, const QString &who, const QString &title, const QString &type) {
    Project project;
    const QTemporaryDir folder;
    const auto file = folder.filePath(u"thing.hackcad"_s);
    if (!project.create(type) || !runCommand(project, "create_part", R"({"name":"Thing"})") || !project.save(file))
        return u"no project"_s;
    QString reason;
    const auto state = Project::publishSample(file, json({{u"folder"_s, space},
                                                   {u"space"_s, true},
                                                   {u"who"_s, who},
                                                   {u"date"_s, u"2026-12-23"_s},
                                                   {u"title"_s, title},
                                                   {u"description"_s, u"Made for the test."_s},
                                                   {u"type"_s, type}}),
                                             &reason);
    return state.value_or(reason);
}

bool approve(const QString &space, const QString &id) {
    return hc_change_samples(json({{u"do"_s, u"approve"_s}, {u"space"_s, space}, {u"id"_s, id}}).constData()) == HC_OK;
}

// Turns approval on in a space, which is off until somebody does (R-LIB-008 C6).
bool askForApproval(const QString &space) {
    QDir().mkpath(space);
    return hc_change_space_library(json({{u"do"_s, u"askForApproval"_s}, {u"space"_s, space}, {u"ask"_s, true}}).constData()) == HC_OK;
}

// The app with a space folder, for a member who is not "grace".
struct App {
    explicit App(const QString &space) {
        settings.setProfileFolder(member.path()); // "My samples" here, never in the member's own folder
        settings.setSpaceFolder(space);
        window.show();
        gallery().read();
        wait();
    }
    QTemporaryDir member;
    Project project;
    Settings settings;
    StartWindow window{project, settings};
    StartScreen &screen = window.startScreen();

    SampleGallery &gallery() const { return *screen.findChild<SampleGallery *>(); }
    void wait() const { QTRY_VERIFY_WITH_TIMEOUT(!gallery().isReading(), 10000); }
    template <typename Widget = QWidget> Widget *find(const QString &name) const { return screen.findChild<Widget *>(name); }
    // The titles of the cards that show, of one origin or all.
    QStringList shown(const QString &origin = {}) const {
        QStringList titles;
        for (auto *card : gallery().findChildren<QAbstractButton *>())
            if (card->objectName().startsWith(u"sample-"_s) && card->isVisibleTo(&gallery()) &&
                (origin.isEmpty() || card->property("origin").toString() == origin))
                titles << card->property("title").toString();
        std::ranges::sort(titles);
        return titles;
    }
};

// A space folder that asks for approval, with four samples of four types and a fifth that waits.
struct Space {
    Space() {
        asks = askForApproval(path);
        const QList<std::pair<QString, QString>> made{{u"Pencil holder"_s, u"print3d"_s},
                                                        {u"Step stool"_s, u"woodworking"_s},
                                                        {u"Blinky badge"_s, u"electronics"_s},
                                                        {u"Vise jaws"_s, u"machining"_s}};
        const QStringList owners{u"ada"_s, u"ben"_s, u"cy"_s, u"dee"_s};
        for (qsizetype i = 0; i < made.size(); ++i) {
            published << publish(path, owners[i], made[i].first, made[i].second);
            approved << approve(path, made[i].first.toLower().replace(u' ', u'-'));
        }
        published << publish(path, u"grace"_s, u"Cable comb"_s, u"print3d"_s);
        // Members who may not write to the samples are not its admin (R-LIB-011 C3).
        QFile::setPermissions(samples(), QFile::ReadOwner | QFile::ExeOwner | QFile::ReadGroup | QFile::ExeGroup);
    }
    ~Space() { QFile::setPermissions(samples(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner); }
    QString samples() const { return QDir(path).filePath(u"samples"_s); }
    QTemporaryDir folder;
    QString path = QDir(folder.path()).filePath(u"space"_s);
    bool asks = false;
    QStringList published;
    QList<bool> approved;
};

} // namespace

class SampleGalleryTest : public QObject {
    Q_OBJECT
private slots:
    void spaceSamplesAndTheFilter();
    void aNewVersionWaits();
    void offlineSpace();
    void startFromASample();
    void theHandheldOpensAsACopy();
    void publishASample();
    void publishAsksToSaveFirst();
    void aSpaceThatRefuses();
};

// TC-2: four cards with picture, title and owner; the 3D print filter; the sample that waits is not shown to other members.
void SampleGalleryTest::spaceSamplesAndTheFilter() {
    Space space;
    QVERIFY(space.asks);
    QCOMPARE(space.published, (QStringList{u"waiting"_s, u"waiting"_s, u"waiting"_s, u"waiting"_s, u"waiting"_s}));
    QCOMPARE(space.approved, (QList<bool>{true, true, true, true}));
    App app(space.path);
    QCOMPARE(app.shown(u"space"_s), (QStringList{u"Blinky badge"_s, u"Pencil holder"_s, u"Step stool"_s, u"Vise jaws"_s}));
    auto *card = app.find<QAbstractButton>(u"sample-pencil-holder"_s);
    QVERIFY(card);
    QVERIFY(card->findChild<QWidget *>(u"picture"_s));
    QVERIFY(card->accessibleName().contains(u"Pencil holder"_s));
    QVERIFY(card->accessibleName().contains(u"ada"_s));
    QVERIFY(card->accessibleName().contains(u"3D print"_s));
    QVERIFY(card->findChild<QLabel *>(u"cardLine1"_s));
    QCOMPARE(card->findChild<QLabel *>(u"cardLine1"_s)->text(), u"ada"_s);
    QCOMPARE(card->findChild<QLabel *>(u"cardLine2"_s)->text(), u"3D print"_s);
    QVERIFY(!app.find(u"samplesOffline"_s)->isVisibleTo(&app.gallery()));

    app.find<QAbstractButton>(u"sampleFilter-print3d"_s)->click();
    QCOMPARE(app.shown(u"space"_s), QStringList{u"Pencil holder"_s});
    QVERIFY(app.shown().contains(u"Pen cup"_s)); // the built-in one of that type
    QVERIFY(!app.shown().contains(u"Night light case"_s));
    app.find<QAbstractButton>(u"sampleFilter-all"_s)->click();
    QCOMPARE(app.shown(u"space"_s).size(), 4);
    QVERIFY(!app.find(u"sample-cable-comb"_s));
}

// C3: a new version of a sample waits beside the one that shows; both have the same ID, and each card shows its own details.
void SampleGalleryTest::aNewVersionWaits() {
    QTemporaryDir folder;
    const auto space = QDir(folder.path()).filePath(u"space"_s);
    QVERIFY(askForApproval(space));
    QCOMPARE(publish(space, LibrarySpace::who(), u"Tool rack"_s, u"print3d"_s), u"waiting"_s);
    QVERIFY(approve(space, u"tool-rack"_s));
    QCOMPARE(publish(space, LibrarySpace::who(), u"Tool rack"_s, u"woodworking"_s), u"waiting"_s);
    App app(space);
    const auto cards = app.gallery().findChildren<QAbstractButton *>(u"sample-tool-rack"_s);
    QCOMPARE(cards.size(), 2);
    for (auto *card : cards) {
        const bool waits = card->property("state").toString() == u"waiting"_s;
        QCOMPARE(card->findChild<QLabel *>(u"cardLine1"_s)->text(), waits ? u"Waiting for approval"_s : LibrarySpace::who());
        card->click();
        QCOMPARE(app.find(u"sampleState"_s)->isVisibleTo(&app.gallery()), waits);
        QCOMPARE(app.find(u"approveSample"_s)->isVisibleTo(&app.gallery()), waits);
    }
    QCOMPARE(app.find<QPushButton>(u"approveSample"_s)->text(), u"Approve"_s);
    QCOMPARE(app.find<QPushButton>(u"returnSample"_s)->text(), u"Return"_s);
}

// TC-3: a space that is not there leaves the built-in samples and says so.
void SampleGalleryTest::offlineSpace() {
    QTemporaryDir folder;
    App app(QDir(folder.path()).filePath(u"unplugged drive"_s));
    QVERIFY(app.find(u"samplesOffline"_s)->isVisibleTo(&app.gallery()));
    QCOMPARE(app.find<QLabel>(u"samplesOffline"_s)->text(), u"Space samples are offline"_s);
    QCOMPARE(app.shown(), (QStringList{u"Handheld"_s, u"Mounting plate"_s, u"Night light case"_s, u"Pen cup"_s, u"Wall shelf"_s}));
}

// C5: a sample opens as a new project without a file, and the sample is not changed.
void SampleGalleryTest::startFromASample() {
    Space space;
    App app(space.path);
    const auto file = QDir(space.samples()).filePath(u"step-stool/sample.hackcad"_s);
    QFile before(file);
    QVERIFY(before.open(QIODevice::ReadOnly));
    const auto bytes = before.readAll();
    app.find<QAbstractButton>(u"sample-step-stool"_s)->click();
    auto *details = app.find(u"sampleDetails"_s);
    QVERIFY(details && details->isVisibleTo(&app.screen));
    QVERIFY(app.find<QLabel>(u"sampleOwner"_s)->text().contains(u"ben"_s));
    app.find<QPushButton>(u"startFromSample"_s)->click();
    QTRY_COMPARE(app.window.windowTitle(), u"Step stool — HackCAD"_s);
    QVERIFY(app.project.path().isEmpty());
    QVERIFY(!app.project.parts().isEmpty());
    QVERIFY(runCommand(app.project, "create_part", R"({"name":"Extra"})"));
    QVERIFY(app.project.save(QDir(space.folder.path()).filePath(u"my stool.hackcad"_s))); // the member's own copy
    app.project.close();
    QFile after(file);
    QVERIFY(after.open(QIODevice::ReadOnly));
    QCOMPARE(after.readAll(), bytes);

    QTRY_VERIFY(app.screen.isVisible());
    app.find<QAbstractButton>(u"sample-sample-wall-shelf"_s)->click(); // a built-in one
    app.find<QPushButton>(u"startFromSample"_s)->click();
    QTRY_COMPARE(app.window.windowTitle(), u"Wall shelf — HackCAD"_s);
    QCOMPARE(app.project.type(), u"woodworking"_s);
    QVERIFY(app.project.path().isEmpty());
}

// R-ELEC-030 TC-2: the Handheld opens as a project that the member names when saving it, and the sample stays as it was.
void SampleGalleryTest::theHandheldOpensAsACopy() {
    const QTemporaryDir folder;
    App app(QDir(folder.path()).filePath(u"space"_s));
    const auto start = [&] {
        QTRY_VERIFY(app.screen.isVisible());
        app.find<QAbstractButton>(u"sampleFilter-electronics"_s)->click();
        QCOMPARE(app.shown(), (QStringList{u"Handheld"_s, u"Night light case"_s}));
        app.find<QAbstractButton>(u"sample-sample-handheld"_s)->click();
        const auto texts = app.gallery().findChildren<QLabel *>();
        QVERIFY(std::ranges::any_of(texts, [](const auto *label) {
            return label->isVisible() && label->text().contains(u"Nobody has printed or built it"_s);
        }));
        app.find<QPushButton>(u"startFromSample"_s)->click();
        QTRY_COMPARE(app.window.windowTitle(), u"Handheld — HackCAD"_s);
        QVERIFY(app.project.path().isEmpty());
        QCOMPARE(app.project.type(), u"electronics"_s);
        QCOMPARE(app.project.parts().size(), 5);
    };
    start();
    if (QTest::currentTestFailed())
        return;
    QVERIFY(runCommand(app.project, "create_part", R"({"name":"Strap"})"));
    const auto file = QDir(folder.path()).filePath(u"my-handheld.hackcad"_s);
    app.window.files().askWhereToSave = [file](const QString &) { return file; };
    QVERIFY(app.window.files().save());
    QTRY_COMPARE(app.window.windowTitle(), u"my-handheld — HackCAD"_s);
    QCOMPARE(app.project.parts().size(), 6);
    app.project.close();
    start(); // five parts again, without the strap
}

// DLG-LIB-02: Project ▸ Publish as sample project puts the project in the gallery chosen, with what is ticked. The space does not
// ask for approval, so the sample is there at once (R-LIB-008 C6).
void SampleGalleryTest::publishASample() {
    QTemporaryDir folder;
    const auto space = QDir(folder.path()).filePath(u"space"_s), saved = QDir(folder.path()).filePath(u"tray.hackcad"_s);
    QVERIFY(QDir().mkpath(space));
    App app(space);
    QVERIFY(app.project.create(u"print3d"_s));
    QVERIFY(runCommand(app.project, "create_part", R"({"name":"Tray"})"));
    QVERIFY(app.project.save(saved));
    auto *action = app.window.findChild<QAction *>(u"projectPublishSample"_s);
    QVERIFY(action && action->isEnabled());
    action->trigger();
    auto *dialog = app.window.findChild<SamplePublishDialog *>();
    QTRY_VERIFY(dialog && dialog->isVisible());
    QCOMPARE(dialog->findChild<QLineEdit *>(u"sampleTitle"_s)->text(), u"tray"_s);
    dialog->findChild<QLineEdit *>(u"sampleTitle"_s)->setText(u"Parts tray"_s);
    auto *gallery = dialog->findChild<QComboBox *>(u"sampleGallery"_s);
    QCOMPARE(gallery->count(), 2);
    QCOMPARE(gallery->currentIndex(), 0); // the space's
    QVERIFY(!dialog->findChild<QCheckBox *>(u"includePinMap"_s)); // the project has none
    QVERIFY(!dialog->findChild<QCheckBox *>(u"includeMotionStudy"_s));
    dialog->findChild<QPushButton *>(u"publishSample"_s)->click();
    QVERIFY(dialog->isPublishing()); // beside the window, which goes on
    QVERIFY(!dialog->findChild<QPushButton *>(u"publishSample"_s)->isEnabled());
    QCOMPARE(dialog->findChild<QPushButton *>(u"publishSample"_s)->text(), u"Publishing…"_s);
    QTRY_VERIFY(!dialog->isVisible());
    QVERIFY(QFileInfo::exists(QDir(space).filePath(u"samples/parts-tray/sample.hackcad"_s)));
    QVERIFY(QFileInfo::exists(QDir(space).filePath(u"samples/parts-tray/picture.png"_s)));
    app.project.close();
    QTRY_VERIFY(app.screen.isVisible());
    app.wait();
    QVERIFY(app.find(u"sample-parts-tray"_s));
    QCOMPARE(app.find(u"sample-parts-tray"_s)->property("state").toString(), u"shown"_s);
}

// DLG-LIB-02 S1: a project with unsaved changes is saved first.
void SampleGalleryTest::publishAsksToSaveFirst() {
    QTemporaryDir folder;
    App app(QDir(folder.path()).filePath(u"space"_s));
    QVERIFY(app.project.create(u"print3d"_s));
    QVERIFY(runCommand(app.project, "create_part", R"({"name":"Tray"})"));
    app.window.findChild<QAction *>(u"projectPublishSample"_s)->trigger();
    auto *dialog = app.window.findChild<SamplePublishDialog *>();
    QTRY_VERIFY(dialog && dialog->isVisible());
    QVERIFY(dialog->findChild<QWidget *>(u"saveFirst"_s)->isVisibleTo(dialog));
    QVERIFY(!dialog->findChild<QPushButton *>(u"publishSample"_s)->isEnabled());
    const auto saved = QDir(folder.path()).filePath(u"tray.hackcad"_s);
    app.window.files().askWhereToSave = [saved](const QString &) { return saved; };
    dialog->findChild<QPushButton *>(u"saveAndContinue"_s)->click();
    QTRY_VERIFY(QFileInfo::exists(saved));
    QVERIFY(!dialog->findChild<QWidget *>(u"saveFirst"_s)->isVisibleTo(dialog));
    QVERIFY(dialog->findChild<QPushButton *>(u"publishSample"_s)->isEnabled());
    // No space folder there: only the member's own gallery can be chosen.
    QVERIFY(!dialog->findChild<QComboBox *>(u"sampleGallery"_s)->isEnabled() ||
            dialog->findChild<QComboBox *>(u"sampleGallery"_s)->currentIndex() == 1);
}

// A title that is another member's: the reason shows in the dialog, which stays open to change the title.
void SampleGalleryTest::aSpaceThatRefuses() {
    QTemporaryDir folder;
    const auto space = QDir(folder.path()).filePath(u"space"_s), saved = QDir(folder.path()).filePath(u"tray.hackcad"_s);
    QCOMPARE(publish(space, u"ada"_s, u"Tray"_s, u"print3d"_s), u"shown"_s);
    App app(space);
    QVERIFY(app.project.create(u"print3d"_s));
    QVERIFY(runCommand(app.project, "create_part", R"({"name":"Tray"})"));
    QVERIFY(app.project.save(saved));
    app.window.findChild<QAction *>(u"projectPublishSample"_s)->trigger();
    auto *dialog = app.window.findChild<SamplePublishDialog *>();
    QVERIFY(dialog);
    auto *publishing = dialog->findChild<QPushButton *>(u"publishSample"_s);
    publishing->click();
    QTRY_VERIFY(!dialog->isPublishing());
    QVERIFY(dialog->isVisible());
    QVERIFY(publishing->isEnabled());
    const auto labels = dialog->findChildren<QLabel *>();
    QVERIFY(std::ranges::any_of(labels, [&](const QLabel *label) {
        return label->isVisibleTo(dialog) && label->text().startsWith(u"Can't publish: "_s) && label->text().contains(u"ada"_s);
    }));
}

QTEST_MAIN(SampleGalleryTest)
#include "sample_gallery_test.moc"
