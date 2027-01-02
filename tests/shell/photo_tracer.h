// Traces a board in the dialog of a photo (DLG-ELEC-07 E5 to E8) as somebody at the screen does: with the mouse, on the photo's own pixels.
#pragma once

#include "board_photo_dialog.h"
#include "photos.h"

#include <QApplication>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QWheelEvent>
#include <QtTest>

using namespace Qt::StringLiterals;

/** The dialog as somebody at the screen uses it. */
struct Tracer {
    BoardPhotoDialog &dialog;

    template <typename T = QWidget> T *find(const QString &name) const {
        auto *found = dialog.findChild<T *>(name);
        if (!found)
            qWarning() << "no" << name;
        return found;
    }
    PhotoCanvas &canvas() const { return dialog.canvas(); }
    QString words(const QString &name) const { return find<QLabel>(name)->text(); }
    QString status() const { return words(u"photoStatus"_s); }
    void press(const QString &button) const { QTest::mouseClick(find<QPushButton>(button), Qt::LeftButton); }
    void type(const QString &field, const QString &text) const {
        auto *line = find<QLineEdit>(field);
        line->setFocus();
        line->selectAll();
        QTest::keyClicks(line, text);
    }
    bool open() const {
        press(u"openPhoto"_s);
        return QTest::qWaitFor([this] { return status() != u"Opening the photo…"_s; }, 20000);
    }
    QImage picture() const { return QImage::fromData(QByteArray::fromBase64(dialog.photo()[u"image"_s].toString().toLatin1())); }

    /** Brings a point of the photo close with the wheel, which keeps it under the pointer. */
    void closeTo(const QPointF &photo) const {
        press(u"photoWhole"_s);
        const auto at = canvas().toView(photo);
        QWheelEvent wheel(at, canvas().mapToGlobal(at), {}, {0, 1200}, Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
        QApplication::sendEvent(&canvas(), &wheel);
    }
    void click(const QPointF &photo) const {
        closeTo(photo);
        QTest::mouseClick(&canvas(), Qt::LeftButton, {}, canvas().toView(photo).toPoint());
    }
    void drag(const QPointF &from, const QPointF &to) const {
        closeTo((from + to) / 2);
        QTest::mousePress(&canvas(), Qt::LeftButton, {}, canvas().toView(from).toPoint());
        QTest::mouseMove(&canvas(), canvas().toView((from + to) / 2).toPoint());
        QTest::mouseMove(&canvas(), canvas().toView(to).toPoint());
        QTest::mouseRelease(&canvas(), Qt::LeftButton, {}, canvas().toView(to).toPoint());
    }

    /** Traces everything where its colour is in the picture that the dialog shows. */
    void markRuler(const QImage &photo) const {
        click(photos::boxOf(photo, photos::RULER_START).center());
        click(photos::boxOf(photo, photos::RULER_END).center());
    }
    void traceBoard(const QImage &photo) const {
        for (const int which : {0, 1, 3, 2})
            click(photos::boxOf(photo, photos::CORNER, photos::quarter(photo, which)).center());
        press(u"traceHole"_s);
        for (int which = 0; which < 4; ++which) {
            const auto hole = photos::boxOf(photo, photos::HOLE, photos::quarter(photo, which));
            drag(hole.center(), {hole.right(), hole.center().y()});
        }
        press(u"tracePort"_s);
        const auto port = photos::boxOf(photo, photos::PORT);
        drag(port.topLeft(), port.bottomRight());
    }
};
