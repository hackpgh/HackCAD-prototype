// The pictures of the steps in the timeline, their hover preview and the Split view (R-HIST-011 TC-1 to TC-5, R-HIST-012 TC-1 to
// TC-3, SCR-MODEL-02 E2, E6, E7, S3, S4, S7, SCR-MODEL-03).
#include "../core/timing.h"
#include "settings.h"
#include "step_views.h"
#include "theme.h"
#include "timeline.h"
#include "timeline_step.h"
#include "viewport_fixture.h"
#include "waiting.h"
#include "workspace_frame.h"

#include <QAction>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QPolygonF>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalSpy>
#include <QToolButton>

#include <algorithm>
#include <cmath>
#include <functional>

using namespace Qt::StringLiterals;

namespace {

QByteArray number(double value) { return QByteArray::number(value, 'g', 17); }

// The four lines of a rectangle from (x, y), w wide and h deep.
QByteArray rectangle(double x, double y, double w, double h) {
    const QByteArray corners[] = {"[" + number(x) + "," + number(y) + "]", "[" + number(x + w) + "," + number(y) + "]",
                                  "[" + number(x + w) + "," + number(y + h) + "]", "[" + number(x) + "," + number(y + h) + "]"};
    QByteArray all;
    for (int i = 0; i < 4; ++i)
        all += QByteArray(i ? "," : "") + R"({"id":"line-)" + QByteArray::number(i + 1) + R"(","kind":"line","start":)" + corners[i] +
               R"(,"end":)" + corners[(i + 1) % 4] + "}";
    return all;
}

// Whether a colour is the orange of a change, as it is lit: a hue between red and yellow, and strong.
bool isOrange(QRgb pixel) {
    const QColor colour(pixel);
    return colour.hsvHue() >= 15 && colour.hsvHue() <= 45 && colour.hsvSaturation() > 100 && colour.value() > 100;
}

// Seven steps of a block of 40 x 40 x 20 mm: three pockets cut into its top, each from a sketch of its own.
struct Steps : Opened {
    StepViews &views;
    explicit Steps(QSize size = {1400, 900}) : Opened("", size), views(*window.findChild<WorkspaceFrame *>()->modes().find<StepViews>()) {
        settings.setShowsPictures(true);
        QVERIFY(runCommand(project, "create_part", R"({"name":"Box"})"));
        QVERIFY(runCommand(project, "add_extrude", R"({"part":"part-1","width":40,"depth":40,"distance":20})")); // extrude-1
        sketch(rectangle(5, 5, 6, 6));                                                                        // sketch-1
        sketch(rectangle(20, 5, 6, 6));                                                                       // sketch-2
        cut("sketch-1", 2);                                                                                   // extrude-2
        cut("sketch-2", 3);                                                                                   // extrude-3
        sketch(rectangle(5, 20, 6, 6));                                                                       // sketch-3
        cut("sketch-3", 4);                                                                                   // extrude-4
        QVERIFY(rebuilt(project));
        QTRY_COMPARE(pictures().shapes().steps.size(), 7);
        QTRY_VERIFY(!pictures().isReading());
        QTRY_VERIFY_WITH_TIMEOUT(allDrawn(), 10000);
    }
    void sketch(const QByteArray &entities) {
        QVERIFY2(runCommand(project, "add_sketch", R"({"part":"part-1","entities":[)" + entities + R"(],"constraints":[]})"),
                 qPrintable(project.problem()));
    }
    // Cut from the top down, as deep as given.
    void cut(const char *sketch, double depth) {
        const auto text = project.query(u"sketch"_s, R"({"sketch":")" + QByteArray(sketch) + "\"}");
        const auto regions = QJsonDocument::fromJson(text.value_or(QByteArray())).object()["regions"_L1].toArray();
        QVERIFY(!regions.isEmpty());
        QVERIFY2(runCommand(project, "add_extrude", R"({"part":"part-1","sketch":")" + QByteArray(sketch) + R"(","regions":[")" +
                                                        regions[0]["name"_L1].toString().toUtf8() + R"("],"operation":"cut","reverse":true,"offset":-20,"distance":)" +
                                                        number(depth) + "}"),
                 qPrintable(project.problem()));
    }
    StepPictures &pictures() { return views.pictures(); }
    Timeline &timeline() { return *window.findChild<Timeline *>(); }
    TimelineStep *button(const QString &step) { return dynamic_cast<TimelineStep *>(timeline().button(step)); }
    QStringList order() const {
        QStringList ids;
        for (const auto &one : views.pictures().shapes().steps)
            ids << one.id;
        return ids;
    }
    bool allDrawn() {
        for (const auto &one : pictures().shapes().steps) {
            const auto picture = pictures().picture(one.id);
            if (one.state != u"not_built"_s && (picture.image.isNull() || picture.pending))
                return false;
        }
        return true;
    }
    QByteArray history() { return project.query(u"history"_s).value_or(QByteArray()); }
    void hover(const QString &step) {
        QEvent enter(QEvent::Enter);
        QApplication::sendEvent(timeline().button(step), &enter);
    }
    void leave(const QString &step) {
        QEvent left(QEvent::Leave);
        QApplication::sendEvent(timeline().button(step), &left);
    }
    // Presses a key where the window takes its shortcuts.
    void key(Qt::Key key) { QTest::keyClick(&window, key); }
    Viewport &left() { return *views.split().left(); }
    static QImage grabbed(QWidget &widget) { return widget.grab().toImage().convertToFormat(QImage::Format_RGB32); }
};

// Whether a point is in a polygon or at most so far from its border: the border of a changed face is drawn half outside it.
bool reaches(const QPolygonF &polygon, const QPointF &at, double reach) {
    if (polygon.containsPoint(at, Qt::OddEvenFill))
        return true;
    for (qsizetype i = 0; i < polygon.size(); ++i) {
        const auto a = polygon[i], b = polygon[(i + 1) % polygon.size()];
        const auto ab = b - a;
        const double t = std::clamp(QPointF::dotProduct(at - a, ab) / QPointF::dotProduct(ab, ab), 0.0, 1.0);
        const auto d = at - (a + ab * t);
        if (std::hypot(d.x(), d.y()) <= reach)
            return true;
    }
    return false;
}

int oranges(const QImage &image) {
    int count = 0;
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x)
            count += isOrange(image.pixel(x, y));
    return count;
}

} // namespace

class ViewportStepViewsTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void onlyChangedStepsAreDrawnAgain();
    void picturesShareOneCamera();
    void nothingIsDrawnDuringARebuild_data();
    void nothingIsDrawnDuringARebuild();
    void failedAndNotBuiltSteps();
    void thePreviewComesAfterHalfASecond();
    void splitView();
    void theLeftPaneCannotBeEdited();
    void aSketchShowsItsDrawing();
};

VIEWPORT_INIT_TEST_CASE(ViewportStepViewsTest)

// R-HIST-011 TC-5 (#253): a sketch step shows its drawing on its plane: before any body, on a face, and an empty one its plane alone.
void ViewportStepViewsTest::aSketchShowsItsDrawing() {
    Opened app("", {1400, 900});
    app.settings.setShowsPictures(true);
    auto &pictures = app.window.findChild<WorkspaceFrame *>()->modes().find<StepViews>()->pictures();
    const auto add = [&](const QByteArray &rest) {
        QVERIFY2(runCommand(app.project, "add_sketch", R"({"part":"part-1","constraints":[],)" + rest + "}"), qPrintable(app.project.problem()));
    };
    QVERIFY(runCommand(app.project, "create_part", R"({"name":"Board"})"));
    add(R"("entities":[)" + rectangle(0, 0, 40, 20) + R"(,{"id":"circle-1","kind":"circle","center":[10,10],"radius":4}])"); // sketch-1, Top
    add(R"("entities":[],"attachment":{"plane":"front"})");                                                                    // sketch-2
    QVERIFY(rebuilt(app.project));
    const auto colours = viewColours(qApp->palette());
    const auto alike = [](QRgb pixel, const QColor &to) {
        const QColor c(pixel);
        return std::abs(c.red() - to.red()) + std::abs(c.green() - to.green()) + std::abs(c.blue() - to.blue()) < 60;
    };
    const auto count = [&](const QImage &image, const std::function<bool(QRgb)> &is) {
        int n = 0;
        for (int y = 0; y < image.height(); ++y)
            for (int x = 0; x < image.width(); ++x)
                n += is(image.pixel(x, y));
        return n;
    };
    const auto image = [&](const QString &step) {
        const auto picture = pictures.picture(step);
        return picture.pending ? QImage() : picture.image.toImage().convertToFormat(QImage::Format_RGB32);
    };
    const auto accents = [&](const QImage &shot) { return count(shot, [&](QRgb p) { return alike(p, colours.accent); }); };
    const auto drawn = [&](const QImage &shot) {
        return count(shot, [&](QRgb p) { return QColor(p) != colours.background; });
    };
    // Before any body: the curves of the first sketch in the accent colour, and the empty sketch's plane.
    QTRY_VERIFY_WITH_TIMEOUT(!image(u"sketch-1"_s).isNull() && !image(u"sketch-2"_s).isNull(), 10000);
    const auto first = image(u"sketch-1"_s), empty = image(u"sketch-2"_s);
    const double ratio = first.devicePixelRatio(); // lines are as many pixels wider
    QVERIFY2(accents(first) > 40 * ratio, qPrintable(QString::number(accents(first))));
    QVERIFY2(drawn(empty) > first.width() * first.height() / 20, qPrintable(QString::number(drawn(empty))));
    QCOMPARE(accents(empty), 0);
    // On a face of a block: the block of the step before, and the circle on its side.
    QVERIFY(runCommand(app.project, "add_extrude", R"({"part":"part-1","width":40,"depth":20,"distance":10})")); // extrude-1
    add(R"("entities":[{"id":"circle-1","kind":"circle","center":[0,0],"radius":3}],"attachment":{"face":{"feature":"extrude-1","path":"extrude-1/line-1/side"}})"); // sketch-3
    QVERIFY(rebuilt(app.project));
    QTRY_VERIFY_WITH_TIMEOUT(!image(u"sketch-3"_s).isNull() && !image(u"extrude-1"_s).isNull() && !image(u"sketch-1"_s).isNull(), 10000);
    const auto block = image(u"extrude-1"_s), onFace = image(u"sketch-3"_s);
    QVERIFY2(accents(onFace) > 10 * ratio, qPrintable(QString::number(accents(onFace))));
    QVERIFY2(accents(onFace) > accents(block) + 10 * ratio, qPrintable(QString::number(accents(onFace)) + u" against "_s + QString::number(accents(block))));
    QVERIFY(accents(image(u"sketch-1"_s)) > 20 * ratio);
    // The hover card draws it too.
    QVERIFY(!pictures.draw(u"sketch-1"_s, {320, 220}, 1).isNull());
}

// R-HIST-011 TC-1 and V1: a change of step 4 draws steps 4 to 7 again and no other; until then they keep their old picture as pending.
void ViewportStepViewsTest::onlyChangedStepsAreDrawnAgain() {
    Steps app;
    const auto steps = app.order();
    QCOMPARE(steps, (QStringList{u"extrude-1"_s, u"sketch-1"_s, u"sketch-2"_s, u"extrude-2"_s, u"extrude-3"_s, u"sketch-3"_s, u"extrude-4"_s}));
    const int before = app.pictures().drawn();
    QList<bool> pending; // of each step, when the new shapes come
    bool hadOld = true;
    QObject::connect(&app.pictures(), &StepPictures::shapesChanged, &app.pictures(), [&] {
        if (!pending.isEmpty() || app.pictures().shapes().steps.size() != 7)
            return;
        for (const auto &id : steps) {
            const auto picture = app.pictures().picture(id);
            pending << picture.pending;
            hadOld = hadOld && !picture.image.isNull();
        }
    });
    QVERIFY(runCommand(app.project, "edit_extrude", R"({"feature":"extrude-2","distance":1.5})"));
    QVERIFY(rebuilt(app.project));
    QTRY_VERIFY(!pending.isEmpty());
    QCOMPARE(pending, (QList<bool>{false, false, false, true, true, true, true}));
    QVERIFY(hadOld);
    QTRY_VERIFY_WITH_TIMEOUT(app.allDrawn(), 10000);
    QTest::qWait(300);
    QCOMPARE(app.pictures().drawn() - before, 4);
    QCOMPARE(app.pictures().drawOrder().mid(app.pictures().drawOrder().size() - 4),
             (QStringList{u"extrude-2"_s, u"extrude-3"_s, u"sketch-3"_s, u"extrude-4"_s}));
}

// R-HIST-011 TC-2, C1 to C3: 160 x 110 times the scale; the same camera for all steps; orange is what the step changed.
void ViewportStepViewsTest::picturesShareOneCamera() {
    Steps app;
    const auto first = app.pictures().picture(u"extrude-1"_s).image;
    QCOMPARE(first.size() / first.devicePixelRatio(), QSize(160, 110));
    QCOMPARE(qRound(first.width() / 160.0 * 100), qRound(app.window.devicePixelRatio() * 100));
    const auto background = viewColours(qApp->palette()).background;
    const auto box = [&](const QString &step) { return shape(app.pictures().picture(step).image.toImage(), background); };
    const auto outline = box(u"extrude-1"_s);
    // The changed edges of a step are drawn a little wider, so its outline may grow by 2 px at most on each side (measured: 2).
    const int reach = qCeil(2 * first.devicePixelRatio());
    QVERIFY(outline.width() > first.width() / 3);
    for (const auto &step : app.order()) { // the pockets do not change the outline of the block
        const auto other = box(step);
        QVERIFY2(std::abs(other.left() - outline.left()) <= reach && std::abs(other.right() - outline.right()) <= reach &&
                     std::abs(other.top() - outline.top()) <= reach && std::abs(other.bottom() - outline.bottom()) <= reach,
                 qPrintable(step));
    }
    // The pocket of extrude-2 and the top it was cut into are orange; the rest of the block is not.
    const auto pocket = app.pictures().picture(u"extrude-2"_s).image.toImage();
    const QSizeF size(pocket.size());
    const auto camera = app.pictures().camera({size.width(), size.height()});
    QPolygonF top;
    for (const Vec3 &corner : {Vec3{0, 0, 20}, Vec3{40, 0, 20}, Vec3{40, 40, 20}, Vec3{0, 40, 20}}) {
        const auto at = camera.project(corner, {size.width(), size.height()}).at;
        top << QPointF(at.x, at.y);
    }
    int inside = 0, all = 0;
    for (int y = 0; y < pocket.height(); ++y)
        for (int x = 0; x < pocket.width(); ++x)
            if (isOrange(pocket.pixel(x, y))) {
                ++all;
                inside += reaches(top, QPointF(x + 0.5, y + 0.5), reach);
            }
    QVERIFY2(all > 100, qPrintable(QString::number(all)));
    QVERIFY2(inside > 0.9 * all, qPrintable(u"%1 of %2"_s.arg(inside).arg(all)));
    QCOMPARE(oranges(app.pictures().picture(u"sketch-1"_s).image.toImage()), 0); // a sketch changes no face
    for (const auto &step : app.order()) { // also sketch-2, which shows what sketch-1 shows and takes its picture
        QApplication::processEvents();
        QVERIFY2(app.button(step)->hasPicture() && !app.button(step)->isPending(), qPrintable(step));
    }
}

void ViewportStepViewsTest::nothingIsDrawnDuringARebuild_data() {
    QTest::addColumn<bool>("begun");
    QTest::newRow("5 ms after the first change") << false;
    QTest::newRow("when the pictures of the first change have begun") << true; // as on a busy computer (#393)
}

// R-HIST-011 TC-3, C5: nothing is begun while a rebuild runs, nor from the shapes of the steps before it; then the steps in sight come
// first. How many pictures of the first change were drawn before the second one came depends on the computer; after it, each step has one.
void ViewportStepViewsTest::nothingIsDrawnDuringARebuild() {
    QFETCH(const bool, begun);
    Steps app({900, 900});
    auto &bar = *app.timeline().findChild<QScrollArea *>()->horizontalScrollBar();
    QVERIFY(bar.maximum() > 0); // not all steps are in sight
    bar.setValue(bar.maximum());
    QApplication::processEvents();
    const auto seen = app.timeline().visibleSteps();
    QVERIFY(!seen.contains(u"extrude-1"_s));
    bool duringRebuild = false;
    int drawn = app.pictures().drawn();
    QObject::connect(&app.pictures(), &StepPictures::pictureChanged, &app.pictures(), [&] {
        if (app.pictures().drawn() != drawn && app.project.rebuild().isRunning)
            duringRebuild = true;
        drawn = app.pictures().drawn();
    });
    const int first = app.pictures().drawn();
    QSignalSpy changed(&app.pictures(), &StepPictures::pictureChanged);
    QVERIFY(sendCommand(app.project, "edit_extrude", R"({"feature":"extrude-1","distance":21})"));
    if (!begun)
        QTest::qWait(5);
    while (begun && app.pictures().drawn() == first)
        QVERIFY(changed.wait(10000)); // which returns at the signal
    QVERIFY(sendCommand(app.project, "edit_extrude", R"({"feature":"extrude-1","distance":22})"));
    const int before = app.pictures().drawn();
    QVERIFY(rebuilt(app.project));
    // The first step changed, so all are drawn again; each sketch shows its own drawing (C9).
    QTRY_VERIFY_WITH_TIMEOUT(app.pictures().drawn() >= before + 7 && !app.pictures().isReading() && app.allDrawn(), 10000);
    QVERIFY(!duringRebuild);
    const auto order = app.pictures().drawOrder().mid(before);
    QCOMPARE(order.size(), 7);
    bool outOfSight = false; // the steps in sight are drawn before all others
    for (const auto &step : order) {
        QVERIFY2(!outOfSight || !seen.contains(step), qPrintable(order.join(u' ')));
        outOfSight = outOfSight || !seen.contains(step);
    }
    QStringList hidden; // then those out of sight, from the first step on
    for (const auto &step : app.order())
        if (!seen.contains(step))
            hidden << step;
    QCOMPARE(order.mid(order.size() - hidden.size()), hidden);
    QCOMPARE(hidden.first(), u"extrude-1"_s);
}

// R-HIST-011 TC-4, C7, C8, SCR-MODEL-02 S3 and S4: a failed step has a cross and a triangle in red, those after it a dashed frame;
// Hide step pictures leaves names and values, and so does a low window.
void ViewportStepViewsTest::failedAndNotBuiltSteps() {
    Steps app;
    QVERIFY(runCommand(app.project, "edit_extrude", R"({"feature":"extrude-2","offset":50})")); // far from the block
    QVERIFY(rebuilt(app.project));
    QTRY_COMPARE(app.pictures().step(u"extrude-2"_s)->state, u"failed"_s);
    QTRY_VERIFY_WITH_TIMEOUT(app.allDrawn(), 10000);
    QApplication::processEvents();
    auto *failed = app.button(u"extrude-2"_s);
    auto *waiting = app.button(u"extrude-3"_s);
    QVERIFY(failed->mark() && failed->mark()->kind == StepMark::Kind::Failed);
    QVERIFY(waiting->mark() && waiting->mark()->kind == StepMark::Kind::NotBuilt);
    const auto reds = [](const QImage &image, const QRect &in) {
        int count = 0;
        for (int y = in.top(); y <= in.bottom(); ++y)
            for (int x = in.left(); x <= in.right(); ++x)
                if (const QColor c(image.pixel(x, y)); c.red() > 170 && c.green() < 90 && c.blue() < 90)
                    ++count;
        return count;
    };
    const auto ratio = failed->devicePixelRatioF();
    const auto inPixels = [ratio](const QRect &rect) {
        return QRect(QPoint(qRound(rect.left() * ratio), qRound(rect.top() * ratio)), rect.size() * ratio);
    };
    const auto shot = Steps::grabbed(*failed);
    QVERIFY2(reds(shot, inPixels(failed->pictureRect())) > 40, "a red cross and triangle");
    // In grey the dashed frame of a step that is not built still shows as dashes: light and dark in turn along its top.
    const auto grey = Steps::grabbed(*waiting).convertToFormat(QImage::Format_Grayscale8);
    const auto frame = inPixels(waiting->pictureRect());
    int turns = 0;
    bool dark = false;
    for (int x = frame.left(); x <= frame.right(); ++x) {
        int darkest = 255;
        for (int y = frame.top() - 1; y <= frame.top() + 1; ++y)
            darkest = std::min(darkest, qGray(grey.pixel(x, std::max(0, y))));
        const bool now = darkest < 200;
        turns += now != dark;
        dark = now;
    }
    QVERIFY2(turns >= 8, qPrintable(QString::number(turns)));
    QVERIFY(app.button(u"extrude-1"_s)->showsPicture());
    auto *toggle = app.timeline().findChild<QToolButton *>(u"pictureToggle"_s);
    QCOMPARE(toggle->text(), u"Hide step pictures"_s);
    const int high = app.timeline().height();
    toggle->click();
    QApplication::processEvents();
    QVERIFY(!app.settings.showsPictures());
    QVERIFY(!app.button(u"extrude-1"_s)->showsPicture());
    QVERIFY(app.timeline().height() < high / 2);
    QCOMPARE(toggle->text(), u"Show step pictures"_s);
    QVERIFY2(app.button(u"extrude-1"_s)->text().startsWith(u"Extrude 1"_s), qPrintable(app.button(u"extrude-1"_s)->text()));
    // In a low window the pictures give their room to the view, and come back when it is high again; the setting stays.
    toggle->click();
    QVERIFY(app.button(u"extrude-1"_s)->showsPicture());
    app.window.resize(1400, Timeline::LOW_WINDOW - 40);
    QTRY_VERIFY(!app.button(u"extrude-1"_s)->showsPicture());
    QVERIFY(app.timeline().height() < high / 2);
    QVERIFY(!toggle->isVisible());
    QVERIFY(app.settings.showsPictures());
    app.window.resize(1400, 900);
    QTRY_VERIFY(app.button(u"extrude-1"_s)->showsPicture());
    QCOMPARE(app.timeline().height(), high);
    QVERIFY(toggle->isVisible());
}

// R-HIST-012 TC-1, C1, C2: the preview comes after half a second on a step, shows that step and goes with the pointer.
void ViewportStepViewsTest::thePreviewComesAfterHalfASecond() {
    Steps app;
    const auto history = app.history();
    QSignalSpy changes(&app.project, &Project::changed);
    QElapsedTimer clock;
    clock.start();
    app.hover(u"sketch-1"_s);
    QTest::qWait(400);
    const auto shown = [&] { return app.views.preview() && app.views.preview()->isVisible(); };
    // The timer never fires early, but a slow computer may wake up only after the picture came.
    QVERIFY(!shown() || clock.elapsed() >= StepViews::WAIT);
    // Then within 200 ms here (600 ms in all), longer on a slower computer such as GitHub's shared Mac (timing::slower()); qWait()
    // and the events of a busy runner come late too, so the time is counted from what the test saw, not from a clock.
    QTRY_VERIFY_WITH_TIMEOUT(shown(), int(std::lround(200 * timing::slower())));
    QVERIFY2(clock.elapsed() >= 400, qPrintable(u"%1 ms"_s.arg(clock.elapsed())));
    QCOMPARE(app.views.previewed(), u"sketch-1"_s);
    auto *preview = app.views.preview();
    QCOMPARE(preview->findChild<QLabel *>(u"previewPlace"_s)->text(), u"Step 2 of 7 · Sketch 1"_s);
    QVERIFY(!preview->findChild<QLabel *>(u"previewPicture"_s)->pixmap().isNull());
    QCOMPARE(preview->findChild<QLabel *>(u"previewCaption"_s)->text(), u"Click the step to roll back to it"_s);
    QVERIFY(preview->findChild<QToolButton *>(u"previewSplit"_s)->isVisible());
    // In the lower right corner of the view.
    const auto corner = app.view.rect().bottomRight() - preview->geometry().bottomRight();
    QVERIFY(corner.x() >= 0 && corner.x() < 40 && corner.y() >= 0 && corner.y() < 40);
    app.leave(u"sketch-1"_s);
    QTRY_VERIFY(!preview->isVisible());
    QCOMPARE(app.history(), history);
    QCOMPARE(changes.count(), 0);
}

// R-HIST-012 TC-2, C3, C5, C7: V opens the Split view for the step under the pointer; the cameras move together until they are
// unlinked; a click on another step changes only the left pane; V closes it; the history is not rolled back.
void ViewportStepViewsTest::splitView() {
    Steps app;
    const auto history = app.history();
    QSignalSpy changes(&app.project, &Project::changed);
    app.hover(u"extrude-2"_s);
    app.key(Qt::Key_V);
    auto &split = app.views.split();
    QVERIFY(split.isOpen());
    QCOMPARE(split.step(), u"extrude-2"_s);
    QApplication::processEvents();
    QVERIFY(app.left().isVisible());
    QVERIFY(std::abs(app.left().width() - app.view.width()) <= 3); // S1: equal in width
    QCOMPARE(app.left().camera().azimuth, app.view.camera().azimuth);
    QCOMPARE(split.header()->findChild<QLabel *>(u"splitLeftLabel"_s)->text(), u"Step 4 of 7 · Extrude 2"_s);
    QCOMPARE(split.header()->findChild<QLabel *>(u"SCR-MODEL-03.E2"_s)->text(), u"Finished part"_s);
    app.left().zoomToFit();
    const auto leftShot = app.left().offScreen();
    QVERIFY2(oranges(leftShot) > 50, "the pocket in orange");
    QCOMPARE(oranges(app.view.offScreen()), 0);
    auto turned = app.view.camera();
    turned.azimuth += 30;
    app.view.setCamera(turned);
    QCOMPARE(app.left().camera().azimuth, turned.azimuth);
    QTest::mouseClick(app.timeline().button(u"extrude-3"_s), Qt::LeftButton);
    QApplication::processEvents();
    QCOMPARE(split.step(), u"extrude-3"_s);
    QCOMPARE(split.header()->findChild<QLabel *>(u"splitLeftLabel"_s)->text(), u"Step 5 of 7 · Extrude 3"_s);
    auto *link = split.header()->findChild<QToolButton *>(u"SCR-MODEL-03.E3"_s);
    QCOMPARE(link->text(), u"Cameras linked"_s);
    link->click();
    QCOMPARE(link->text(), u"Cameras separate"_s);
    const auto still = app.left().camera().azimuth;
    turned.azimuth += 30;
    app.view.setCamera(turned);
    QCOMPARE(app.left().camera().azimuth, still);
    app.key(Qt::Key_V);
    QVERIFY(!split.isOpen());
    QVERIFY(!app.left().isVisible());
    QVERIFY(!split.header()->isVisible());
    QCOMPARE(app.history(), history);
    QCOMPARE(changes.count(), 0);
    // Esc closes it too (SCR-MODEL-03 I5).
    app.hover(u"extrude-2"_s);
    app.key(Qt::Key_V);
    QVERIFY(split.isOpen());
    app.key(Qt::Key_Escape);
    QVERIFY(!split.isOpen());
    // While the history is rolled back, the right pane is the part as rolled back (E2 as built).
    QTest::mouseClick(app.timeline().button(u"extrude-3"_s), Qt::LeftButton);
    QTRY_VERIFY(app.timeline().isRolledBack());
    app.hover(u"extrude-2"_s);
    app.key(Qt::Key_V);
    QVERIFY(split.isOpen());
    QCOMPARE(split.header()->findChild<QLabel *>(u"SCR-MODEL-03.E2"_s)->text(), u"Part as rolled back"_s);
    app.key(Qt::Key_V);
}

// R-HIST-012 TC-3, C6, C8: a drag on the left pane makes no step; a click on a face opens the step that made it.
void ViewportStepViewsTest::theLeftPaneCannotBeEdited() {
    Steps app;
    QSignalSpy changes(&app.project, &Project::changed);
    QSignalSpy opened(&app.timeline(), &Timeline::editWanted); // its panel opens again (#34)
    app.hover(u"extrude-4"_s);
    app.key(Qt::Key_V);
    QApplication::processEvents();
    auto &left = app.left();
    left.setCamera({{20, 20, 20}, 0, 90, 60, false}); // from above
    const auto size = render::Size{double(left.width()), double(left.height())};
    const auto seen = [&](const Vec3 &point) {
        const auto at = left.camera().project(point, size).at;
        return QPointF(at.x, at.y);
    };
    const auto send = [&](QEvent::Type type, const QPointF &at, Qt::MouseButton button, Qt::MouseButtons buttons) {
        QMouseEvent event(type, at, left.mapToGlobal(at), button, buttons, Qt::NoModifier);
        QApplication::sendEvent(&left, &event);
    };
    const auto onTop = seen({30, 30, 20});
    send(QEvent::MouseButtonPress, onTop, Qt::LeftButton, Qt::LeftButton);
    for (int i = 1; i <= 10; ++i)
        send(QEvent::MouseMove, onTop + QPointF(4 * i, 0), Qt::NoButton, Qt::LeftButton);
    send(QEvent::MouseButtonRelease, onTop + QPointF(40, 0), Qt::LeftButton, Qt::NoButton);
    QCOMPARE(changes.count(), 0);
    QVERIFY(app.views.split().isOpen());
    left.setCamera({{20, 20, 20}, 0, 90, 60, false});
    // The floor of the pocket of extrude-2 was made by it.
    const auto floor = seen({8, 8, 18});
    send(QEvent::MouseMove, floor, Qt::NoButton, Qt::NoButton);
    QVERIFY(left.hovered() && left.hovered()->kind == Kind::face);
    send(QEvent::MouseButtonPress, floor, Qt::LeftButton, Qt::LeftButton);
    send(QEvent::MouseButtonRelease, floor, Qt::LeftButton, Qt::NoButton);
    QTRY_COMPARE(opened.count(), 1);
    QCOMPARE(opened.first().first().toString(), u"extrude-2"_s);
    QVERIFY(!app.views.split().isOpen());
    const auto *banner = app.window.findChild<QLabel *>(u"editedStep"_s);
    QVERIFY(banner);
    QTRY_VERIFY(banner->isVisible() && banner->text().contains(u"Extrude 2"_s));
    QCOMPARE(changes.count(), 0);
}

QTEST_MAIN(ViewportStepViewsTest)
#include "viewport_step_views_test.moc"
