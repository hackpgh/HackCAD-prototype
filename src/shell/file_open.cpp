#include "file_open.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QFileOpenEvent>

#include <functional>
#include <utility>

FileOpenRequests::FileOpenRequests(std::function<void(const QString &)> open, QObject *parent)
    : QObject(parent), m_open(std::move(open)) {
    QCoreApplication::instance()->installEventFilter(this);
}

QString FileOpenRequests::projectArgument(const QStringList &arguments) {
    for (qsizetype i = 1; i < arguments.size(); ++i) {
        const QFileInfo file(arguments[i]);
        if (!arguments[i].startsWith(QLatin1Char('-')) && file.suffix().compare(QLatin1StringView("hackcad"), Qt::CaseInsensitive) == 0)
            return file.absoluteFilePath();
    }
    return {};
}

bool FileOpenRequests::eventFilter(QObject *watched, QEvent *event) {
    if (watched == QCoreApplication::instance() && event->type() == QEvent::FileOpen) {
        const auto file = static_cast<QFileOpenEvent *>(event)->file();
        if (!file.isEmpty()) {
            m_open(file);
            return true;
        }
    }
    return QObject::eventFilter(watched, event);
}
