/**
 * @file
 * The way of something that a member measured into My library (DLG-LIB-03, DLG-ELEC-08): what the core says of it, its name and its file.
 */
#pragma once

#include <hackcad/hc_library.h>

#include <QJsonObject>
#include <QObject>
#include <QString>

class LibraryRail;

/** What the dialogs for measured parts share. The file is written beside the window, and the project is never changed. */
class MeasuredPart : public QObject {
    Q_OBJECT
public:
    /** How the core is asked what it makes of the readings: JSON in, JSON out. */
    using Ask = hc_status (*)(const char *described, const char **answer);

    /** The rail must live longer. */
    MeasuredPart(LibraryRail &rail, Ask ask, QObject *parent);

    /** The answer of the core to what is known; only `problem` when it cannot read it. The day is added here. */
    QJsonObject ask(QJsonObject described) const;
    /** Whether the library has a part with this ID. */
    bool isTaken(const QString &id) const;
    /** This name, or with the first number that no part has. */
    QString freeName(const QString &name) const;
    /** Puts the part file into My library; `saved` or `refused` follows. */
    void save(const QString &file);
    bool isSaving() const { return !m_sent.isEmpty(); }

signals:
    void saved();
    /** It was not saved, with the reason. */
    void refused(const QString &reason);

private:
    LibraryRail &m_rail;
    Ask m_ask;
    QString m_sent; ///< The file that is being saved.
};
