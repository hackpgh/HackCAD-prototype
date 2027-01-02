// A board from a photo (DLG-ELEC-07 E5 to E8, R-ELEC-039 TC-2): a photo that lies on its side is opened and traced with the mouse on its
// own pixels, a ruler that disagrees is told, and the board gets the typed length; what the saved project has of the photo.
#include "board_photo_dialog.h"
#include "graphics.h"
#include "measure_table.h"
#include "module_bench.h"
#include "photo_tracer.h"
#include "reference_board_mode.h"
#include "step_edit.h"
#include "viewport_fixture.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <functional>

namespace {

using Qt::StringLiterals::operator""_L1;
using module_bench::Bench;

/** Opens the photo of the tool Reference board and does something in its dialog, which a modal dialog allows only from within. */
void inDialog(ReferenceBoardMode &mode, const std::function<void(const Tracer &)> &work) {
    bool isThere = false;
    QTimer::singleShot(0, &mode, [&] {
        auto *dialog = qobject_cast<BoardPhotoDialog *>(QApplication::activeModalWidget());
        isThere = dialog;
        if (!dialog)
            return;
        if (QTest::qWaitForWindowActive(dialog))
            work({*dialog});
        if (dialog->isVisible())
            dialog->reject();
    });
    mode.tracePhoto();
    QVERIFY(isThere);
}

/** A photo on the disk, in a folder whose name must not get into a project. */
struct Phone {
    QTemporaryDir folder;
    QString path = QDir(folder.path()).filePath(u"IMG_4711 holiday.jpg"_s);

    explicit Phone(const QByteArray &bytes = photos::fromPhone(photos::board())) {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(bytes);
    }
    /** What a project saves: its own entries are not compressed, so their words can be found. */
    QByteArray saved(Project &project) const {
        QFile file(QDir(folder.path()).filePath(u"saved.hackcad"_s));
        return project.save(file.fileName()) && file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }
};

/** Within a pixel of the photo, 0.1 mm, unless said otherwise: that is how well the marks are found in a JPEG. */
bool isAbout(double value, double wanted, double most = 0.1) {
    if (std::abs(value - wanted) <= most)
        return true;
    qWarning() << value << "instead of" << wanted;
    return false;
}

} // namespace

class BoardPhotoTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void tiltedPhotoGivesABoardOfTheTypedLength();
    void toolsWaitForTheRuler();
    void badPhotosAreRefusedAndTheOldOneStays();
    void keptPhotoComesBackWithItsTrace();
    void marksAreMovedByMouseAndKeys();
    void measuredHolesCanGoAgain();
};

VIEWPORT_INIT_TEST_CASE(BoardPhotoTest)

// R-ELEC-039 TC-2, C1, C2, C4 and C5.
void BoardPhotoTest::tiltedPhotoGivesABoardOfTheTypedLength() {
    const Phone phone;
    Bench bench;
    auto &mode = bench.mode<ReferenceBoardMode>();
    mode.setAskPhoto([&] { return phone.path; });
    bench.start<ReferenceBoardMode>(u"reference_board"_s);
    inDialog(mode, [&](const Tracer &tracer) {
        QVERIFY(tracer.open());
        const auto photo = tracer.picture();
        QCOMPARE(photo.size(), QSize(1600, 1200)); // upright
        tracer.type(u"rulerLength"_s, u"100 mm"_s);
        tracer.markRuler(photo);
        tracer.traceBoard(photo);
        // A mark stands on a pixel of the screen, which is about two of the photo.
        static const QRegularExpression traced(u"^You traced ([0-9.]+) mm\\. Type the real length\\.$"_s);
        const auto told = traced.match(tracer.words(u"photoTraced"_s));
        QVERIFY2(told.hasMatch() && isAbout(told.captured(1).toDouble(), 98.6, 0.1), qPrintable(tracer.words(u"photoTraced"_s)));
        const auto *use = tracer.find<QPushButton>(u"usePhoto"_s);
        const auto *tilted = tracer.find<QLabel>(u"photoTilted"_s);
        QVERIFY(!use->isEnabled() && !tilted->isVisible()); // the real length is always asked
        tracer.type(u"trueLength"_s, u"99 mm"_s);
        QVERIFY(use->isEnabled() && !tilted->isVisible());
        tracer.press(u"photoWhole"_s);
        const auto shown = tracer.canvas().grab().toImage(); // the photo stays in sight below the marks
        const QRectF board(tracer.canvas().toView(photos::BOARD.topLeft()), tracer.canvas().toView(photos::BOARD.bottomRight()));
        const auto scale = shown.devicePixelRatio();
        const auto inside = QRectF(board.topLeft() * scale, board.size() * scale).toRect();
        const auto green = photos::boxOf(shown, QColor(0, 70, 30), inside).size();
        QVERIFY2(green.width() > 0.9 * inside.width() && green.height() > 0.9 * inside.height(), qPrintable(u"%1 × %2 of %3 × %4"_s.arg(green.width()).arg(green.height()).arg(inside.width()).arg(inside.height())));
        tracer.type(u"trueLength"_s, u"103.53 mm"_s); // 5 % more than the ruler says
        QVERIFY(tilted->isVisible());
        QCOMPARE(tilted->text(), u"The photo may be tilted. Check the ruler line."_s);
        QVERIFY2(use->isEnabled() && tracer.status().endsWith(u"4 holes, 1 port"_s), qPrintable(tracer.status()));
        tracer.press(u"usePhoto"_s);
    });
    QVERIFY(bench.answered<ReferenceBoardMode>());
    QTRY_VERIFY2(bench.find<QPushButton>(u"referenceOk"_s)->isEnabled(), qPrintable(bench.find<QLabel>(u"referenceProblem"_s)->text()));
    bench.find<QPushButton>(u"referenceOk"_s)->click();
    QVERIFY(bench.ended());

    const auto board = bench.read(u"modules"_s)["boards"_L1][0].toObject();
    QCOMPARE(board["length"_L1].toDouble(), 103.53);
    QVERIFY(isAbout(board["width"_L1].toDouble(), 63)); // 60 mm, as much larger
    const auto step = bench.read(u"step_settings"_s, {{u"feature"_s, board["feature"_L1]}})["settings"_L1].toObject();
    const auto holes = step["holes"_L1].toArray();
    QCOMPARE(holes.size(), 4);
    for (const auto &hole : holes) { // 4 mm from the edges and 3.2 mm wide, as much larger; the soft edge in the photo hides up to a pixel on each side
        const double x = hole["x"_L1].toDouble(), y = hole["y"_L1].toDouble();
        QVERIFY(isAbout(std::min(x, 103.53 - x), 4.2) && isAbout(std::min(y, 63 - y), 4.2) && isAbout(hole["diameter"_L1].toDouble(), 3.36, 0.2));
    }
    const auto port = step["ports"_L1][0];
    QCOMPARE(port["edge"_L1].toString(), u"front"_s);
    QVERIFY(isAbout(port["distance"_L1].toDouble(), 46.72, 0.1) && isAbout(port["width"_L1].toDouble(), 9.45, 0.15));

    // C6: nothing of the photo is in the project.
    const auto saved = phone.saved(bench.project);
    QVERIFY(!saved.isEmpty());
    for (const auto &word : {QByteArray("/9j/"), QByteArray("\"photo\""), QByteArray("IMG_4711"), photos::CAMERA})
        QVERIFY2(!saved.contains(word), word.constData());
}

// DLG-ELEC-07.S2
void BoardPhotoTest::toolsWaitForTheRuler() {
    const Phone phone;
    Project project;
    project.create(u"electronics"_s);
    BoardPhotoDialog dialog(project, [&] { return phone.path; });
    dialog.show();
    QVERIFY(QTest::qWaitForWindowActive(&dialog));
    const Tracer tracer{dialog};
    QCOMPARE(tracer.status(), u"Open a photo first."_s);
    QCOMPARE(dialog.canvas().accessibleDescription(), u"Take the photo from straight above, with a ruler beside the board."_s); // as it is painted
    const QStringList tools{u"traceOutline"_s, u"traceHole"_s, u"tracePort"_s};
    const auto areOn = [&](bool isOn) {
        return std::ranges::all_of(tools, [&](const auto &tool) { return tracer.find<QPushButton>(tool)->isEnabled() == isOn && (tracer.find<QPushButton>(tool)->toolTip() == u"Mark the ruler first."_s) != isOn; });
    };
    QVERIFY(areOn(false));
    QVERIFY(tracer.open());
    QVERIFY(areOn(false) && tracer.status().startsWith(u"Mark the ruler first."_s));
    QVERIFY(tracer.find<QPushButton>(u"traceRuler"_s)->isChecked());
    tracer.markRuler(tracer.picture());
    QVERIFY(areOn(true) && tracer.find<QPushButton>(u"traceOutline"_s)->isChecked()); // and goes on by itself
    tracer.type(u"rulerLength"_s, u"0"_s);
    QCOMPARE(tracer.status(), u"Type how long the line is on the ruler."_s);
    tracer.type(u"rulerLength"_s, u"10 cm"_s);
    QCOMPARE(tracer.status(), u"Click the four corners of the board: 0 of 4."_s);
    QTest::keyClick(&dialog.canvas(), Qt::Key_PageDown);
    QTest::keyClick(&dialog.canvas(), Qt::Key_Delete); // an end of the ruler line
    QVERIFY(areOn(false) && tracer.find<QPushButton>(u"traceRuler"_s)->isChecked());
}

// The window is not held up, and a file that is no photo does not take away the one that is being traced.
void BoardPhotoTest::badPhotosAreRefusedAndTheOldOneStays() {
    const Phone phone(photos::fromPhone(photos::board(3)));
    const Phone text("Dear maker, this is no photo.");
    QString path = phone.path;
    Project project;
    project.create(u"electronics"_s);
    BoardPhotoDialog dialog(project, [&] { return path; });
    dialog.show();
    QVERIFY(QTest::qWaitForWindowActive(&dialog));
    const Tracer tracer{dialog};
    tracer.press(u"openPhoto"_s);
    QCOMPARE(tracer.status(), u"Opening the photo…"_s); // it is read beside the window
    QVERIFY(!tracer.find<QPushButton>(u"usePhoto"_s)->isEnabled());
    QVERIFY(QTest::qWaitFor([&] { return tracer.canvas().hasPhoto(); }, 20000));
    QCOMPARE(tracer.words(u"photoName"_s), u"IMG_4711 holiday.jpg"_s);
    tracer.markRuler(tracer.picture());
    path = text.path;
    QVERIFY(tracer.open());
    QVERIFY2(tracer.status().startsWith(u"This is not a JPEG"_s), qPrintable(tracer.status()));
    QVERIFY(tracer.canvas().hasPhoto() && tracer.canvas().hasRuler());
    path.clear(); // somebody cancels the choice of a file
    tracer.press(u"openPhoto"_s);
    QVERIFY(tracer.canvas().hasRuler());
}

// C6 and I3: only on request, without what the camera wrote, and it can be taken out again.
void BoardPhotoTest::keptPhotoComesBackWithItsTrace() {
    const Phone phone;
    Bench bench;
    auto &mode = bench.mode<ReferenceBoardMode>();
    mode.setAskPhoto([&] { return phone.path; });
    bench.start<ReferenceBoardMode>(u"reference_board"_s);
    inDialog(mode, [&](const Tracer &tracer) {
        QVERIFY(tracer.open());
        const auto photo = tracer.picture();
        tracer.type(u"rulerLength"_s, u"100 mm"_s);
        tracer.markRuler(photo);
        tracer.traceBoard(photo);
        tracer.type(u"trueLength"_s, u"98.6 mm"_s);
        QVERIFY(!tracer.find<QCheckBox>(u"keepPhoto"_s)->isChecked());
        tracer.find<QCheckBox>(u"keepPhoto"_s)->click();
        tracer.press(u"usePhoto"_s);
    });
    QVERIFY(bench.answered<ReferenceBoardMode>());
    QTRY_VERIFY(bench.find<QPushButton>(u"referenceOk"_s)->isEnabled());
    bench.find<QPushButton>(u"referenceOk"_s)->click();
    QVERIFY(bench.ended());
    auto saved = phone.saved(bench.project);
    QVERIFY(saved.contains("/9j/")); // the start of a JPEG in Base64
    for (const auto &word : {QByteArray("IMG_4711"), QByteArray("holiday"), phone.folder.path().toUtf8(), photos::CAMERA, photos::CAMERA.toBase64(), photos::WORDS, QByteArray("Exif")})
        QVERIFY2(!saved.contains(word), word.constData());

    const auto id = bench.read(u"modules"_s)["boards"_L1][0]["feature"_L1].toString();
    const auto kept = QByteArray::fromBase64(bench.read(u"reference_board_photo"_s, {{u"feature"_s, id}})["image"_L1].toString().toLatin1());
    for (const int kind : photos::segmentsOf(kept))
        QVERIFY(QList<int>({0xE0, 0xDB, 0xC0, 0xC4, 0xDA}).contains(kind)); // no segment for a place, a camera or a remark
    QVERIFY(!QImage::fromData(kept).isNull());

    bench.mode<StepEdit>().edit(id);
    QVERIFY(bench.answered<ReferenceBoardMode>());
    inDialog(mode, [&](const Tracer &tracer) {
        QVERIFY(QTest::qWaitFor([&] { return tracer.canvas().hasPhoto(); }, 20000));
        QCOMPARE(tracer.canvas().corners(), 4);
        QCOMPARE(tracer.canvas().holes(), 4);
        QCOMPARE(tracer.canvas().ports(), 1);
        QCOMPARE(tracer.find<QLineEdit>(u"trueLength"_s)->text(), u"98.6 mm"_s);
        QVERIFY(tracer.find<QCheckBox>(u"keepPhoto"_s)->isChecked() && tracer.find<QPushButton>(u"usePhoto"_s)->isEnabled());
        tracer.find<QCheckBox>(u"keepPhoto"_s)->click();
        tracer.press(u"usePhoto"_s);
    });
    QVERIFY(bench.answered<ReferenceBoardMode>());
    QTRY_VERIFY(bench.find<QPushButton>(u"referenceOk"_s)->isEnabled());
    bench.find<QPushButton>(u"referenceOk"_s)->click();
    QVERIFY(bench.ended());
    saved = phone.saved(bench.project);
    QVERIFY(!saved.isEmpty() && !saved.contains("/9j/") && !saved.contains("\"photo\""));
}

// E7: each mark stays editable. A1: without a mouse too.
void BoardPhotoTest::marksAreMovedByMouseAndKeys() {
    const Phone phone;
    Project project;
    project.create(u"electronics"_s);
    BoardPhotoDialog dialog(project, [&] { return phone.path; });
    dialog.show();
    QVERIFY(QTest::qWaitForWindowActive(&dialog));
    const Tracer tracer{dialog};
    QVERIFY(tracer.open());
    auto &canvas = dialog.canvas();
    tracer.markRuler(tracer.picture());
    const auto from = canvas.trace()["ruler"_L1]["from"_L1];
    const QPointF start(from["x"_L1].toDouble(), from["y"_L1].toDouble());
    tracer.drag(start, start + QPointF(20, 10));
    const auto moved = canvas.trace()["ruler"_L1]["from"_L1];
    QVERIFY(isAbout(moved["x"_L1].toDouble(), start.x() + 20, 0.6) && isAbout(moved["y"_L1].toDouble(), start.y() + 10, 0.6));

    canvas.setFocus();
    tracer.press(u"photoWhole"_s);
    tracer.press(u"traceHole"_s);
    canvas.setFocus();
    QTest::keyClick(&canvas, Qt::Key_Space);
    QCOMPARE(canvas.holes(), 1);
    const auto hole = canvas.trace()["holes"_L1][0];
    QVERIFY(isAbout(hole["at"_L1]["x"_L1].toDouble(), 800, 1)); // the middle of the view
    QTest::keyClick(&canvas, Qt::Key_Right, Qt::ShiftModifier);
    QTest::keyClick(&canvas, Qt::Key_Up);
    QTest::keyClick(&canvas, Qt::Key_Plus);
    const auto after = canvas.trace()["holes"_L1][0];
    QVERIFY(isAbout(after["at"_L1]["x"_L1].toDouble() - hole["at"_L1]["x"_L1].toDouble(), 10, 1e-6));
    QVERIFY(isAbout(after["at"_L1]["y"_L1].toDouble() - hole["at"_L1]["y"_L1].toDouble(), -1, 1e-6));
    QVERIFY(after["diameter"_L1].toDouble() > hole["diameter"_L1].toDouble());
    QVERIFY(!canvas.accessibleDescription().isEmpty());
    QTest::keyClick(&canvas, Qt::Key_Delete);
    QCOMPARE(canvas.holes(), 0);
}

// What is left out of a change stays as it was, so the panel has to say that there are none.
void BoardPhotoTest::measuredHolesCanGoAgain() {
    Bench bench;
    bench.run(u"add_reference_board"_s, {{u"length"_s, 60}, {u"width"_s, 40}, {u"holes"_s, QJsonArray{QJsonObject{{u"x"_s, 5}, {u"y"_s, 5}, {u"diameter"_s, 2.5}}}}});
    const auto board = [&] { return bench.read(u"modules"_s)["boards"_L1][0].toObject(); };
    QCOMPARE(board()["holes"_L1].toInt(), 1);
    auto &mode = bench.mode<ReferenceBoardMode>();
    bench.mode<StepEdit>().edit(board()["feature"_L1].toString());
    QVERIFY(bench.answered<ReferenceBoardMode>());
    QCOMPARE(mode.panel().holes().rows()->first()["diameter"_L1].toDouble(), 2.5);
    mode.panel().pattern().setCurrentIndex(0);
    QVERIFY(bench.answered<ReferenceBoardMode>());
    QTRY_VERIFY(bench.find<QPushButton>(u"referenceOk"_s)->isEnabled());
    bench.find<QPushButton>(u"referenceOk"_s)->click();
    QVERIFY(bench.ended());
    QCOMPARE(board()["holes"_L1].toInt(), 0);
}

QTEST_MAIN(BoardPhotoTest)
#include "board_photo_test.moc"
