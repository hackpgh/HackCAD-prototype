// What the view shows while the core rebuilds: R-HIST-002 TC-3. A gate holds the rebuild; nothing depends on the computer's speed.
#include "../core/eval_fixtures.h"

#include "viewport_fixture.h"

#include "theme.h"

#include <QDir>
#include <QTimer>

#include <array>

using Qt::StringLiterals::operator""_s;

class ViewportRebuildTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void theOldModelStaysUntilTheNewOne();
    void theLastGoodModelStays();
    void pictures();
};

VIEWPORT_INIT_TEST_CASE(ViewportRebuildTest)

namespace {

// How much of the picture is not background.
int drawn(Opened &opened) {
    const auto image = opened.view.grab().toImage();
    const auto ground = image.pixel(image.width() / 2, 2);
    int count = 0;
    for (int y = 0; y < image.height(); y += 2)
        for (int x = image.width() / 4; x < image.width() * 3 / 4; x += 2)
            count += difference(image.pixel(x, y), ground) > 40;
    return count;
}

} // namespace

void ViewportRebuildTest::theOldModelStaysUntilTheNewOne() {
    Opened opened(R"("width":40.31,"depth":20,"distance":10)");
    opened.look(StandardView::front, {20, 10, 10}, 60);
    const int before = drawn(opened);
    QVERIFY(before > 100);
    evals::Gate gate;
    const evals::Probed probe([&gate](const eval::Step &step) -> std::optional<kernel::Failure> {
        gate.pass(step.values.at("distance"));
        return {};
    });
    QVERIFY(sendCommand(opened.project, "edit_extrude", R"({"feature":"extrude-1","distance":30.31})"));
    QVERIFY(gate.came(30.31));
    const auto atTheEnd = qScopeGuard([&gate] { gate.open(); });
    QApplication::processEvents();
    QCOMPARE(drawn(opened), before);
    // It turns, and is picked.
    const auto camera = opened.view.camera();
    opened.drag(Qt::MiddleButton, {300, 300}, {380, 340});
    QVERIFY(!(opened.view.camera() == camera));
    QVERIFY(drawn(opened) > 100);
    opened.look(StandardView::front, {20, 10, 10}, 60);
    opened.click(opened.seen({20, 0, 5}));
    QCOMPARE(int(opened.selected().size()), 1);
    opened.window.selection().clear();
    QVERIFY(opened.project.rebuild().isRunning);

    // Every picture from here to the new model has a model in it.
    int least = before, most = 0;
    connect(&opened.project, &Project::bodiesChanged, &opened.view, [&] { least = std::min(least, drawn(opened)); }, Qt::DirectConnection);
    gate.open();
    while (opened.project.rebuild().isRunning) {
        QApplication::processEvents(QEventLoop::WaitForMoreEvents);
        const int now = drawn(opened);
        least = std::min(least, now);
        most = std::max(most, now);
    }
    QVERIFY2(least > before / 2, qPrintable(QString::number(least)));
    QVERIFY2(most > before * 2, qPrintable(u"%1 of %2"_s.arg(most).arg(before))); // three times as high
}

void ViewportRebuildTest::theLastGoodModelStays() {
    Opened opened("");
    QVERIFY(runCommand(opened.project, "create_part", R"({"name":"Lid"})"));
    QVERIFY(runCommand(opened.project, "add_parameter", R"({"name":"lid","formula":"10 mm"})"));
    QVERIFY(runCommand(opened.project, "add_extrude", R"({"part":"part-1","width":40.32,"depth":20,"distance":"lid"})"));
    opened.look(StandardView::front, {20, 10, 10}, 60);
    const int before = drawn(opened);
    QVERIFY(before > 100);
    QVERIFY(runCommand(opened.project, "edit_parameter", R"({"parameter":"parameter-1","formula":"-5 mm"})"));
    opened.look(StandardView::front, {20, 10, 10}, 60);
    QVERIFY(opened.window.findChild<QWidget *>(u"SCR-MODEL-01.E5"_s)->isVisible());
    QVERIFY(drawn(opened) > 100); // the banner makes the view lower, and with it the model
}

// Only for people, in the folder that HACKCAD_REBUILD_PICTURES names.
void ViewportRebuildTest::pictures() {
    const QDir folder(qEnvironmentVariable("HACKCAD_REBUILD_PICTURES"));
    if (!qEnvironmentVariableIsSet("HACKCAD_REBUILD_PICTURES"))
        QSKIP("HACKCAD_REBUILD_PICTURES names no folder");
    QVERIFY(folder.mkpath(u"."_s));
    const std::array<std::pair<Theme, const char *>, 3> themes{{{Theme::Light, "light"}, {Theme::Dark, "dark"}, {Theme::HighContrast, "contrast"}}};
    const auto scale = qRound(qGuiApp->devicePixelRatio() * 100);
    Opened opened("");
    QVERIFY(runCommand(opened.project, "create_part", R"({"name":"Box"})"));
    QVERIFY(runCommand(opened.project, "add_extrude", R"({"part":"part-1","width":80,"depth":50,"distance":30})"));
    QVERIFY(runCommand(opened.project, "create_part", R"({"name":"Lid"})"));
    QVERIFY(runCommand(opened.project, "add_parameter", R"({"name":"lid","formula":"12 mm"})"));
    QVERIFY(runCommand(opened.project, "add_extrude", R"({"part":"part-2","width":100.33,"depth":60,"distance":"lid"})"));
    const auto save = [&](const QString &what) {
        for (const auto &[theme, name] : themes) {
            useTheme(theme);
            for (int k = 0; k < 3; ++k) // some controls take the new colours a moment later
                QApplication::processEvents();
            QVERIFY(opened.window.grab().save(folder.filePath(u"%1 %2 %3.png"_s.arg(what, QLatin1StringView(name)).arg(scale))));
        }
        useTheme(Theme::Light);
    };
    {
        evals::Gate gate;
        const evals::Probed probe([&gate](const eval::Step &step) -> std::optional<kernel::Failure> {
            gate.pass(step.values.at("distance"));
            return {};
        });
        const auto open = qScopeGuard([&gate] { gate.open(); });
        QVERIFY(sendCommand(opened.project, "edit_extrude", R"({"feature":"extrude-1","distance":31.33})"));
        QTRY_VERIFY(opened.window.findChild<QWidget *>(u"rebuildLine"_s)->isVisible());
        save(u"rebuilding"_s);
        gate.open();
        QVERIFY(opened.project.waitForRebuild());
    }
    QVERIFY(runCommand(opened.project, "edit_parameter", R"({"parameter":"parameter-1","formula":"-5 mm"})"));
    save(u"a step failed"_s);
}

QTEST_MAIN(ViewportRebuildTest)
#include "viewport_rebuild_test.moc"
