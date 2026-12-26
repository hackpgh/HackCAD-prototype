/**
 * @file
 * The space library on the library rail (SCR-LIB-01 E8, S4, S5, DLG-LIB-04 I1): which libraries are shown, whether the space's is
 * offline, the parts the member sent, and for its admin the way to the requests.
 */
#pragma once

#include "library_parts.h"

#include <QWidget>

class QLabel;
class QToolButton;

/**
 * Three chips, My library, Space and Built-in, all on at first (E8); a badge after Space with the number of parts that wait
 * for the admin and of suggestions for their owner, while there are any (I1); a grey line with Retry while the space folder cannot be reached (S4); and the parts the member sent that wait or
 * came back, with the reason (S5).
 */
class LibrarySpace : public QWidget {
    Q_OBJECT
public:
    explicit LibrarySpace(QWidget *parent = nullptr);

    /** Shows the state of the space library as a reading found it; `who` is the member, as requests name their owner. */
    void showSpace(const LibraryParts::Space &space, const QString &who);
    /** Whether parts of this origin are shown: `member`, `space` or `builtIn` (E8). */
    bool shows(const QString &origin) const;

    /** The member's name as requests name their owner: that of the account on this computer. */
    static QString who();

signals:
    /** A chip was switched. */
    void originsChanged();
    /** Retry was clicked on the offline line. */
    void retryWanted();
    /** The badge was clicked. */
    void reviewWanted();

private:
    QToolButton *m_mine, *m_space, *m_builtIn, *m_review;
    QWidget *m_offline;
    QLabel *m_sent;
};
