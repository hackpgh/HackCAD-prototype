#include "library_drag.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDrag>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMimeData>
#include <QMouseEvent>
#include <QWidget>

#include <utility>

namespace {

const QString DRAGGED = QStringLiteral("application/x-hackcad-library-part");

/** The library is read by each HackCAD for itself, so a part is dragged within one only. */
QByteArray thisProgram() { return QByteArray::number(QCoreApplication::applicationPid()) + ' '; }

} // namespace

LibraryDrag::LibraryDrag(QWidget &from, Carried carried, Picture picture)
    : QObject(&from), m_from(from), m_carried(std::move(carried)), m_picture(std::move(picture)) {
    from.installEventFilter(this);
}

QMimeData *LibraryDrag::dragData(const LibraryInsertion &insertion) {
    QJsonObject settings;
    for (auto setting = insertion.settings.constBegin(); setting != insertion.settings.constEnd(); ++setting)
        settings.insert(setting.key(), setting.value());
    const QJsonObject part{{QStringLiteral("part"), insertion.part},
                           {QStringLiteral("size"), insertion.size},
                           {QStringLiteral("as"), insertion.mode},
                           {QStringLiteral("settings"), settings}};
    auto *data = new QMimeData;
    data->setData(DRAGGED, thisProgram() + QJsonDocument(part).toJson(QJsonDocument::Compact));
    return data;
}

LibraryInsertion LibraryDrag::insertionIn(const QMimeData &data) {
    const auto carried = data.data(DRAGGED);
    if (!carried.startsWith(thisProgram()))
        return {};
    const auto part = QJsonDocument::fromJson(carried.mid(thisProgram().size())).object();
    LibraryInsertion insertion{.part = part[QLatin1String("part")].toString(),
                               .size = part[QLatin1String("size")].toString(),
                               .mode = part[QLatin1String("as")].toString(),
                               .settings = {}};
    const auto settings = part[QLatin1String("settings")].toObject();
    for (auto setting = settings.constBegin(); setting != settings.constEnd(); ++setting)
        insertion.settings.insert(setting.key(), setting.value().toString());
    return insertion;
}

bool LibraryDrag::eventFilter(QObject *watched, QEvent *event) {
    const auto type = event->type();
    if (type == QEvent::MouseButtonPress) {
        const auto &press = *static_cast<QMouseEvent *>(event);
        m_pressed.reset();
        if (press.button() == Qt::LeftButton && !m_carried(press.position().toPoint()).part.isEmpty())
            m_pressed = press.position().toPoint();
    } else if (type == QEvent::MouseMove && m_pressed) {
        const auto from = *m_pressed;
        if ((static_cast<QMouseEvent *>(event)->position().toPoint() - from).manhattanLength() >= QApplication::startDragDistance()) {
            m_pressed.reset();
            auto *drag = new QDrag(&m_from);
            drag->setMimeData(dragData(m_carried(from)));
            drag->setPixmap(m_picture(from));
            drag->exec(Qt::CopyAction);
        }
        return true; // it does not select the cards that it goes over
    } else if (type == QEvent::MouseButtonRelease) {
        m_pressed.reset();
    }
    return QObject::eventFilter(watched, event);
}
