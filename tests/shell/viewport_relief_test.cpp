// The tool Relief in the window: a picture or a model as a carved body, its sizes, what is refused, where it lies, and the depth picture as a
// file (R-CAM-031, R-CAM-032, DLG-CAM-05).
#include "decoration_table.h"
#include "place_fields.h"
#include "preview_ghost.h"
#include "relief_mode.h"
#include "relief_panel.h"
#include "relief_pictures.h"
#include "relief_source.h"
#include "theme.h"
#include "value_field.h"
#include "viewport_fixture.h"

#include <QCheckBox>
#include <QComboBox>
#include <QJsonDocument>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QSlider>
#include <QToolButton>

#include <optional>

class ViewportReliefTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void aPictureBecomesABody();
    void sizesThatDoNotGoTogether();
    void whatCannotBeRead();
    void coarseStepsAndSmoothing();
    void onAFaceAndOpenedAgain();
    void aroundARod();
    void aModelAndItsDepthPicture();
    void leftWithoutAPicture();
};

VIEWPORT_INIT_TEST_CASE(ViewportReliefTest)

namespace {

using namespace decoration_table;

struct Carving : Table {
    using Table::Table;

    ReliefMode &mode() const { return *window.findChild<ReliefMode *>(); }
    ReliefPanel &panel() const { return mode().panel(); }
    ReliefSource &source() const { return panel().source(); }
    void start() {
        window.tools().start(u"carved_relief"_s);
        settleLayout();
    }
    /** Chooses a file, as the button does after the question. */
    bool choose(const QString &name, const QByteArray &bytes) {
        const auto path = file(name, bytes);
        source().setAsk([path] { return path; });
        source().fileButton().click();
        return isRead();
    }
    bool isRead() const {
        return QTest::qWaitFor([this] { return !source().isReading(); }, 60000);
    }
    /** The preview of what the panel has now. */
    bool shown() const {
        QTest::qWait(200); // a slider at rest
        return QTest::qWaitFor([this] { return mode().shownGhost().isCurrent() && (mode().shownGhost().body() || mode().shownGhost().isFailed()); }, 60000);
    }
    QPushButton &ok() const { return *panel().findChild<QPushButton *>(u"DLG-CAM-05.E7"_s); }
    QString text(const QString &name) const {
        const auto *label = panel().findChild<QLabel *>(name);
        return label && label->isVisible() ? label->text() : QString();
    }
    QString problem() const { return text(u"reliefProblem"_s); }
    QStringList steps() const {
        QStringList names;
        for (const auto &part : project.parts())
            for (const auto &feature : part.features)
                names << feature.name;
        return names;
    }
    QJsonObject settingsOf(const QString &step) const {
        const auto found = project.query(u"step_settings"_s, QJsonDocument(QJsonObject{{u"feature"_s, step}}).toJson());
        return QJsonDocument::fromJson(found.value_or(QByteArray())).object()["settings"_L1].toObject();
    }
};

QByteArray domePng(int width = 200, int height = 100, bool isFine = true) { return relief_pictures::png(relief_pictures::dome(width, height, isFine)); }

} // namespace

// trace: R-CAM-031.C1, C4, C5, DLG-CAM-05
void ViewportReliefTest::aPictureBecomesABody() {
    Carving on;
    on.start();
    QCOMPARE(on.window.tools().active(), u"carved_relief"_s);
    QCOMPARE(on.source().words().text(), u"Choose a grayscale picture, or use a model"_s); // S1
    QCOMPARE(on.hint(), u"Choose a grayscale picture, drop one here, or use a model"_s);
    QVERIFY(!on.ok().isEnabled());
    QCOMPARE(on.ok().text(), u"Create relief"_s);
    QCOMPARE(on.mode().hasPicked(u"picture"_s), std::optional(false)); // the first step of its card (R-TYPE-013 C3)

    QVERIFY(on.choose(u"dome.png"_s, domePng()));
    QVERIFY2(on.source().hasPicture(), qPrintable(on.source().problem()));
    QCOMPARE(on.mode().hasPicked(u"picture"_s), std::optional(true));
    QCOMPARE(on.source().words().text(), u"dome.png\n200 × 100 pixels\n16-bit"_s);
    QCOMPARE(on.panel().field(u"width"_s).formula(), u"4 in"_s);
    QVERIFY(on.panel().linked().isChecked());
    QVERIFY(!on.panel().field(u"height"_s).isVisible());
    QCOMPARE(on.text(u"reliefLinkedHeight"_s), u"2 in"_s);
    QVERIFY(on.panel().notes().contains(u"HackCAD has no cuts for reliefs yet"_s));
    QVERIFY(!on.panel().notes().contains(u"levels"_s));
    QVERIFY(on.shown());
    QVERIFY2(!on.mode().shownGhost().isFailed(), qPrintable(on.mode().shownGhost().reason()));
    QVERIFY(on.ok().isEnabled());
    QVERIFY2(on.panel().notes().contains(u"more than 0.002 in on"_s), qPrintable(on.panel().notes())); // not rounded to a fraction
    settleLayout();
    QVERIFY(isWholeIn(on.panel()));

    const auto before = on.steps();
    on.ok().click();
    QVERIFY2(rebuilt(on.project), qPrintable(on.project.problem()));
    QCOMPARE(on.steps(), before + QStringList{u"Relief 1"_s});
    QCOMPARE(on.window.tools().active(), QString());
    QVERIFY(on.view.scene().find("carved_relief-1"));
    on.project.undo(); // one step
    QCOMPARE(on.steps(), before);
}

// trace: R-CAM-031.C6, C7, TC-2
void ViewportReliefTest::sizesThatDoNotGoTogether() {
    Carving on;
    on.start();
    QVERIFY(on.choose(u"dome.png"_s, domePng()));
    type(on.panel().field(u"depth"_s), u"0"_s);
    QCOMPARE(on.problem(), u"The depth has to be more than 0."_s);
    QVERIFY(!on.ok().isEnabled());
    QVERIFY(!on.mode().hintFades()); // a message, however often the tool was used (R-TYPE-014 C4)
    type(on.panel().field(u"depth"_s), u"15 mm"_s);
    type(on.panel().field(u"base"_s), u"6 mm"_s);
    QCOMPARE(on.problem(), QString());
    QVERIFY(on.mode().hintFades());
    type(on.panel().field(u"stock"_s), u"19 mm"_s);
    QVERIFY2(on.problem().startsWith(u"Leaves nothing below the carving"_s), qPrintable(on.problem())); // S3
    QVERIFY(!on.ok().isEnabled());
    type(on.panel().field(u"base"_s), u"0"_s);
    QCOMPARE(on.problem(), u"The base has to be more than 0."_s);
    type(on.panel().field(u"base"_s), u"4 mm"_s);
    QCOMPARE(on.problem(), QString());
    type(on.panel().field(u"width"_s), u"0"_s);
    QCOMPARE(on.problem(), u"The width has to be more than 0."_s);
    type(on.panel().field(u"width"_s), u"100 mm"_s);

    // Stretched on purpose: the height starts where it was.
    on.panel().linked().click();
    QVERIFY(on.panel().field(u"height"_s).isVisible());
    const auto height = on.project.readLength(on.panel().field(u"height"_s).formula());
    QVERIFY(height && std::abs(*height - 50) < 0.01);
    type(on.panel().field(u"height"_s), u"80 mm"_s);
    type(on.panel().field(u"fade"_s), u"60 mm"_s);
    QVERIFY2(on.problem().startsWith(u"The edge fade can be"_s), qPrintable(on.problem()));
    type(on.panel().field(u"fade"_s), u"10 mm"_s);
    QCOMPARE(on.panel().fade().value(), 25); // of 40 mm
    QVERIFY(on.shown());
    QVERIFY(on.ok().isEnabled());
    on.ok().click();
    QVERIFY(rebuilt(on.project));
    QCOMPARE(on.settingsOf(u"carved_relief-1"_s)["height"_L1].toDouble(), 80.0);
    QCOMPARE(on.settingsOf(u"carved_relief-1"_s)["fade"_L1].toDouble(), 10.0);
}

// trace: R-CAM-031.C10, TC-4
void ViewportReliefTest::whatCannotBeRead() {
    Carving on;
    const auto before = on.steps();
    on.start();
    QVERIFY(on.choose(u"list.png"_s, "milk, eggs and a 1/4 in bit"));
    QVERIFY2(on.problem().contains(u"HackCAD can read PNG, JPEG and TIFF pictures"_s), qPrintable(on.problem())); // S4
    QVERIFY(on.problem().startsWith(u"list.png"_s));
    QVERIFY(!on.ok().isEnabled());
    const auto png = domePng();
    QVERIFY(on.choose(u"cut.png"_s, png.first(png.size() / 2)));
    QVERIFY2(on.problem().contains(u"incomplete"_s), qPrintable(on.problem()));
    QTest::keyClick(&on.view, Qt::Key_Return);
    QCOMPARE(on.steps(), before);
    QVERIFY(on.choose(u"dome.png"_s, png)); // and a good one after it
    QCOMPARE(on.problem(), QString());
}

// trace: R-CAM-031.C8, DLG-CAM-05.S2, A1
void ViewportReliefTest::coarseStepsAndSmoothing() {
    Carving on;
    on.start();
    QImage coloured(40, 40, QImage::Format_RGB888);
    for (int x = 0; x < 40; ++x)
        for (int y = 0; y < 40; ++y)
            coloured.setPixelColor(x, y, QColor(6 * x, 3 * y, 20));
    QVERIFY(on.choose(u"colours.png"_s, relief_pictures::png(coloured)));
    QVERIFY(on.source().words().text().contains(u"The colours were turned into grey."_s)); // I2
    QVERIFY(on.choose(u"coarse.png"_s, domePng(100, 100, false)));
    QVERIFY(on.source().words().text().endsWith(u"8-bit"_s));
    QVERIFY2(on.panel().notes().startsWith(u"This picture has 256 levels, so steps of "_s), qPrintable(on.panel().notes()));
    on.panel().smoothing().setValue(10); // of a quarter of 4 in
    QCOMPARE(on.project.readLength(on.panel().field(u"smoothing"_s).formula()).value_or(0), 2.54);
    QVERIFY(!on.panel().notes().contains(u"levels"_s));
    on.panel().smoothing().setValue(100);
    QCOMPARE(on.problem(), QString()); // the end of the slider is still taken
    on.panel().fade().setValue(100);
    QCOMPARE(on.problem(), QString());
    on.panel().highButton(false).click();
    QVERIFY(on.shown());
    QVERIFY2(!on.mode().shownGhost().isFailed(), qPrintable(on.mode().shownGhost().reason()));
    on.ok().click();
    QVERIFY(rebuilt(on.project));
    QCOMPARE(on.settingsOf(u"carved_relief-1"_s)["high"_L1].toString(), u"black"_s);
}

// trace: R-CAM-031.C9, DLG-CAM-05.I1
void ViewportReliefTest::onAFaceAndOpenedAgain() {
    Carving on;
    on.start();
    QVERIFY(on.drop(on.file(u"dome.png"_s, domePng()), on.seen(100, 100)));
    QCOMPARE(on.window.tools().active(), u"carved_relief"_s);
    QVERIFY(on.isRead() && on.source().hasPicture());
    QCOMPARE(on.text(u"reliefGround"_s), u"At the origin"_s);
    QCOMPARE(on.panel().direction().currentText(), u"Down"_s);
    on.click(on.seen(100, 100));
    QVERIFY(!on.mode().face().isEmpty());
    QCOMPARE(on.text(u"reliefGround"_s), u"On the picked face"_s);
    QCOMPARE(on.panel().direction().currentText(), u"Up"_s);
    QVERIFY(on.shown());
    QVERIFY2(!on.mode().shownGhost().isFailed(), qPrintable(on.mode().shownGhost().reason()));
    on.ok().click();
    QVERIFY(rebuilt(on.project));
    const auto step = u"carved_relief-1"_s;
    const auto made = on.settingsOf(step);
    QVERIFY(made["raised"_L1].toBool() && !made["face"_L1].toObject().isEmpty());

    QVERIFY(on.mode().editStep(step, u"carved_relief"_s, u"carved_relief"_s));
    QCOMPARE(on.ok().text(), u"OK"_s);
    QVERIFY(on.source().isStored());
    QVERIFY(on.source().words().text().startsWith(u"The picture in the project"_s));
    QVERIFY(QTest::qWaitFor([&] { return !on.source().picture().thumbnail.isNull(); }, 10000));
    type(on.panel().field(u"depth"_s), u"8 mm"_s);
    QCOMPARE(on.panel().field(u"stock"_s).formula(), QString()); // what was left empty is empty, not 0
    QVERIFY2(on.ok().isEnabled(), qPrintable(on.problem()));
    on.ok().click();
    QVERIFY2(rebuilt(on.project), qPrintable(on.project.problem()));
    auto changed = on.settingsOf(step);
    QCOMPARE(changed["depth"_L1].toDouble(), 8.0);
    changed["depth"_L1] = made["depth"_L1];
    QCOMPARE(changed, made); // the picture and the rest stay
    on.project.undo();
    QVERIFY(rebuilt(on.project));
    QCOMPARE(on.settingsOf(step), made);

    // Away from the face again.
    QVERIFY(on.mode().editStep(step, u"carved_relief"_s, u"carved_relief"_s));
    emit on.panel().clearWanted();
    QCOMPARE(on.text(u"reliefGround"_s), u"At the origin"_s);
    on.ok().click();
    QVERIFY(rebuilt(on.project));
    QVERIFY(on.settingsOf(step)["face"_L1].toObject().isEmpty());
}

// trace: R-CAM-031.C9, DLG-CAM-05.E8
void ViewportReliefTest::aroundARod() {
    Carving on;
    QVERIFY(run(on.project, u"add_sketch"_s,
                {{u"part"_s, u"part-1"_s}, {u"attachment"_s, QJsonObject{{u"plane"_s, u"top"_s}}}, {u"constraints"_s, QJsonArray()},
                 {u"entities"_s, QJsonArray{QJsonObject{{u"id"_s, u"circle-1"_s}, {u"kind"_s, u"circle"_s}, {u"center"_s, QJsonArray{100, -100}}, {u"radius"_s, 30}}}}}));
    QVERIFY(run(on.project, u"add_extrude"_s, {{u"part"_s, u"part-1"_s}, {u"sketch"_s, u"sketch-1"_s}, {u"regions"_s, QJsonArray{u"circle-1"_s}}, {u"distance"_s, 80}}));
    QVERIFY(rebuilt(on.project));
    const auto front = render::direction(render::StandardView::front);
    on.view.setCamera({{100, -100, 40}, front.azimuth, front.elevation, 120, false});
    on.start();
    QVERIFY(on.choose(u"dome.png"_s, domePng()));
    type(on.panel().field(u"width"_s), u"40 mm"_s);
    type(on.panel().field(u"depth"_s), u"4 mm"_s);
    type(on.panel().field(u"base"_s), u"1 mm"_s);
    on.click(on.seen(100, -130, 40));
    QCOMPARE(on.text(u"reliefGround"_s), u"Around the picked face"_s);
    QVERIFY(on.shown());
    QVERIFY2(!on.mode().shownGhost().isFailed(), qPrintable(on.mode().shownGhost().reason()));
    on.ok().click();
    QVERIFY2(rebuilt(on.project), qPrintable(on.project.problem()));
    QVERIFY(on.view.scene().find("carved_relief-1"));
}

// trace: R-CAM-032.C1, C3, C7, C8, TC-3
void ViewportReliefTest::aModelAndItsDepthPicture() {
    Carving on;
    on.start();
    on.source().modelButton().click();
    QVERIFY(on.isRead());
    QVERIFY2(on.problem().contains(u"flat"_s), qPrintable(on.problem())); // the panel has no heights
    QTest::keyClick(&on.view, Qt::Key_Escape);

    on.start();
    QVERIFY(on.choose(u"dome.png"_s, domePng(300, 300)));
    type(on.panel().field(u"width"_s), u"60 mm"_s);
    type(on.panel().field(u"depth"_s), u"12 mm"_s);
    QVERIFY(on.shown());
    on.ok().click();
    QVERIFY(rebuilt(on.project));

    on.start();
    on.source().modelButton().click();
    auto &bodies = on.source().bodyBox();
    QVERIFY(bodies.isVisible() && on.source().sideBox().isVisible());
    QStringList labels;
    for (const auto *label : on.panel().findChildren<QLabel *>())
        labels << label->text();
    QVERIFY(labels.contains(u"Body"_s) && labels.contains(u"Seen from"_s) && labels.contains(u"Direction"_s));
    bodies.setCurrentIndex(bodies.findData(u"carved_relief-1"_s));
    QVERIFY(bodies.currentIndex() >= 0);
    QVERIFY(on.isRead());
    QVERIFY2(on.source().model().has_value(), qPrintable(on.source().problem()));
    const auto length = [&](const QString &key) { return on.project.readLength(on.panel().field(key).formula()).value_or(0); };
    QVERIFY(std::abs(length(u"width"_s) - 60) < 0.11); // true scale
    QVERIFY(std::abs(length(u"depth"_s) - 12) < 0.05);
    QVERIFY(on.panel().notes().contains(u"The relief stays as it is when the model changes."_s));
    type(on.panel().field(u"depth"_s), u"6 mm"_s);
    on.panel().findChild<QPushButton *>(u"reliefTrueScale"_s)->click();
    QVERIFY(std::abs(length(u"depth"_s) - 12) < 0.05);

    const auto target = on.folder.filePath(u"depths.png"_s);
    on.mode().setAskFile([&](QWidget &, const QString &) { return target; });
    on.source().saveButton().click();
    QImage saved(target);
    QCOMPARE(saved.format(), QImage::Format_Grayscale16);
    const auto samples = [&] { return QJsonDocument::fromJson(on.source().picture().kept.toUtf8()).object()["samples"_L1].toString(); };
    const auto kept = samples();
    QFile file(target);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QVERIFY(on.choose(u"again.png"_s, file.readAll()));
    QVERIFY(!kept.isEmpty() && samples() == kept);
}

void ViewportReliefTest::leftWithoutAPicture() {
    Carving on;
    const auto before = on.steps();
    on.start();
    on.source().read(on.file(u"dome.png"_s, domePng(2000, 1500)));
    QTest::keyClick(&on.view, Qt::Key_Escape); // while it is being read
    QCOMPARE(on.window.tools().active(), QString());
    QTest::qWait(500);
    QVERIFY(!on.source().hasPicture());
    QVERIFY(!on.panel().isVisible());
    QCOMPARE(on.steps(), before);
}

QTEST_MAIN(ViewportReliefTest)
#include "viewport_relief_test.moc"
