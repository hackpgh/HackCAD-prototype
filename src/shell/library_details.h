/**
 * @file
 * The details of a library part in the rail (SCR-LIB-01 E4, E5; UXR-LIB-001): its sizes, settings and where they come from, and how it is
 * inserted (SCR-LIB-02 E1 to E3, UXR-LIB-002 C3).
 */
#pragma once

#include "library_parts.h"

#include <QHash>
#include <QList>
#include <QPair>
#include <QWidget>

#include <memory>

/** What people chose to insert: a part in a size, as which, and the open settings that they changed (SCR-LIB-02 E1 to E3). */
struct LibraryInsertion {
    QString part, size;
    QString mode;                      ///< `reference`, `part` or `footprint`.
    QHash<QString, QString> settings; ///< Changed settings by name, as formulas such as "24 mm".
};

class QComboBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;

/**
 * One part at a time: a picture, the size list, the settings of the size, its source and, for a part that is bought or cut to length, the check note; and what
 * it is inserted as, with one line that says what that means (SCR-LIB-02 E1 to E3, UXR-LIB-002 C3), and Insert.
 */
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
    /** What is chosen, as Insert or a drag of the picture inserts it. */
    LibraryInsertion insertion() const;
    /** The picture of the part, which can be dragged into the model. */
    QLabel &picture() const { return *m_picture; }
    /** Whether Insert can be used: a project is open. */
    void setInsertable(bool insertable);
    /** The parts of the open project, by ID and name, one of which can go with a suggestion as its changed copy. */
    void setProjectParts(const QList<QPair<QString, QString>> &parts);

    /** What a mode means, in one line: what it does, and whether the part is in the parts list and in exports (UXR-LIB-002 C3). */
    static QString explanation(const QString &mode, bool bought, bool cut = false);

signals:
    /** Another size was chosen, whose picture the details want. */
    void pictureWanted(const QString &id, const QString &size);
    /** Back to the list of parts. */
    void closed();
    /** Insert was clicked. */
    void insertWanted(const LibraryInsertion &insertion);
    /** "Bring back version …" was clicked, which the admin of the space library sees on a part with earlier versions (R-LIB-008 C5). */
    void bringBackWanted(const QString &id, const QString &version);
    /** A suggestion to the owner of a space part was sent (SCR-LIB-01.E6, R-LIB-010 C2), with the project part that is its changed copy, if any. */
    void suggestWanted(const QString &id, const QString &text, const QString &copyPart);

private:
    QWidget *makeOwner();
    void showOwner(const LibraryParts::Part &part);
    void showSize();
    void showMode();
    /** The newest kept version of a space part other than its own, which its admin may bring back; empty otherwise. */
    QString earlierVersion() const;

    std::shared_ptr<const LibraryParts> m_parts;
    QString m_id;
    QLabel *m_name, *m_picture, *m_source, *m_check;
    QComboBox *m_sizes, *m_mode;
    QFormLayout *m_settings;
    QLabel *m_explanation;
    QPushButton *m_insert, *m_bringBack;
    QLabel *m_owner;
    QPushButton *m_suggest, *m_send;
    QWidget *m_ownerLine, *m_suggestion;
    QPlainTextEdit *m_suggestText;
    QComboBox *m_copy;
    QHash<QString, QLineEdit *> m_fields; ///< The open settings, by name.
    QHash<QString, QString> m_shown;      ///< Their values as the size has them.
    bool m_bought = false, m_cut = false;
};
