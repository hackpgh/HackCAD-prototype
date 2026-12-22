/**
 * @file
 * The details of a library part in the rail (SCR-LIB-01 E4, E5; UXR-LIB-001): its sizes, settings and where they come from.
 */
#pragma once

#include "library_parts.h"

#include <QWidget>

#include <memory>

class QComboBox;
class QFormLayout;
class QLabel;

/** One part at a time: a picture, the size list, the settings of the size, its source and, for a bought part, the check note. */
class LibraryDetails : public QWidget {
    Q_OBJECT
public:
    explicit LibraryDetails(QWidget *parent = nullptr);

    /** Shows a part of a library, in the size its card shows. */
    void showPart(std::shared_ptr<const LibraryParts> parts, const QString &id);
    /** The part shown; empty when none. */
    const QString &part() const { return m_id; }
    /** The size chosen. */
    QString size() const;
    /** Shows the picture of the part in a size, if that part and size are still chosen. */
    void setPicture(const QString &id, const QString &size, const QImage &picture);

signals:
    /** Another size was chosen, whose picture the details want. */
    void pictureWanted(const QString &id, const QString &size);
    /** Back to the list of parts. */
    void closed();

private:
    void showSize();

    std::shared_ptr<const LibraryParts> m_parts;
    QString m_id;
    QLabel *m_name, *m_picture, *m_source, *m_check;
    QComboBox *m_sizes;
    QFormLayout *m_settings;
};
