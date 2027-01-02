#include "drawing_drop.h"

#include "drawing_file.h"
#include "library_drag.h"
#include "project_files.h"
#include "sketch_shelf.h"
#include "viewport.h"

#include <QDropEvent>
#include <QFileDialog>
#include <QMimeData>
#include <QTimer>

#include <functional>
#include <utility>

DrawingDrop::DrawingDrop(Viewport &viewport, std::function<bool()> isWanted, std::function<void(const QString &path, const QPointF &at)> drop,
                         QObject *parent, std::function<QStringList(const QMimeData &data)> files)
    : QObject(parent), m_viewport(viewport), m_isWanted(std::move(isWanted)), m_drop(std::move(drop)),
      m_files(files ? std::move(files) : &DrawingFile::filesIn) {
    m_viewport.setAcceptDrops(true);
    m_viewport.installEventFilter(this);
}

bool DrawingDrop::eventFilter(QObject *watched, QEvent *event) {
    const auto type = event->type();
    if (watched != &m_viewport || (type != QEvent::DragEnter && type != QEvent::DragMove && type != QEvent::Drop) || !m_isWanted())
        return false;
    auto &drop = *static_cast<QDropEvent *>(event); // the base of all three
    if (!SketchShelf::sketchIn(*drop.mimeData()).isEmpty() || !LibraryDrag::insertionIn(*drop.mimeData()).part.isEmpty())
        return false;
    const auto files = m_files(*drop.mimeData());
    if (files.size() != 1 || !(drop.possibleActions() & Qt::CopyAction))
        return false;
    drop.setDropAction(Qt::CopyAction); // or the file manager would take the file away
    drop.accept();
    if (type == QEvent::Drop)
        QTimer::singleShot(0, this, [this, path = files.first(), at = drop.position()] { m_drop(path, at); });
    return true;
}

QString askForFile(const Project &project, const Settings &settings, Viewport &viewport, const QString &title, const QString &filter) {
    return QFileDialog::getOpenFileName(viewport.window(), title, ProjectFiles::folderOf(project, settings), filter);
}

QString askForDrawing(const Project &project, const Settings &settings, Viewport &viewport) {
    return askForFile(project, settings, viewport, DrawingDrop::tr("Choose a drawing"), DrawingFile::filter());
}
