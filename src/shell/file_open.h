/**
 * @file
 * A `.hackcad` file that the system asks the app to open: double-clicked, or dropped on its icon (R-APP-018 C4).
 */
#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

#include <functional>

/**
 * Hands each file the system asks to open to a function: on macOS as an event of the application, elsewhere as an argument
 * of the program. Watches the application from its making until it goes.
 */
class FileOpenRequests : public QObject {
    Q_OBJECT
public:
    /** Watches the application; `open` gets each file. */
    explicit FileOpenRequests(std::function<void(const QString &)> open, QObject *parent = nullptr);

    /** The project file among the arguments of the program, after its own name; empty when there is none. */
    static QString projectArgument(const QStringList &arguments);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    std::function<void(const QString &)> m_open;
};
