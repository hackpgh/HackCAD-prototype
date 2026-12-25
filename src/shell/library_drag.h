/**
 * @file
 * Dragging a library part out of the rail (SCR-LIB-01.I1, SCR-LIB-02).
 */
#pragma once

#include "library_details.h"

#include <QObject>
#include <QPixmap>
#include <QPoint>

#include <functional>
#include <optional>

class QMimeData;
class QWidget;

/**
 * Starts a drag from a widget that shows library parts, as the cards of the rail and the picture of the details: what it carries is
 * for this window's 3D view only (LibraryPlacing).
 */
class LibraryDrag : public QObject {
    Q_OBJECT
public:
    /** What a drag from a place of the widget carries; no part when nothing can be dragged from there. */
    using Carried = std::function<LibraryInsertion(const QPoint &)>;
    /** The picture under the pointer while a part is dragged from there. */
    using Picture = std::function<QPixmap(const QPoint &)>;

    /** Goes with the widget. */
    LibraryDrag(QWidget &from, Carried carried, Picture picture);

    /** A part as a drag carries it. */
    static QMimeData *dragData(const LibraryInsertion &insertion);
    /** The part that a drag of this HackCAD carries; no part when it carries something else. */
    static LibraryInsertion insertionIn(const QMimeData &data);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QWidget &m_from;
    Carried m_carried;
    Picture m_picture;
    std::optional<QPoint> m_pressed;
};
