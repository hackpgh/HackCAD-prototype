/**
 * @file
 * The banner over the view that tells of a board from KiCad: it was read again, or its file is missing or broken (SCR-ELEC-04 E2).
 */
#pragma once

#include "linked_boards.h"

#include <QFrame>
#include <QString>

class QLabel;
class QPushButton;
class WrappedLabel;

/** Tells of one board, and stays until it is dismissed or what it says is over. */
class LinkedBanner : public QFrame {
    Q_OBJECT
public:
    explicit LinkedBanner(QWidget *parent = nullptr);

    /**
     * Shows the notice of a board, or hides the banner when there is none. Screen readers hear each new sentence.
     * @param lost the steps that lost what they used with the reload; empty for none
     */
    void tell(const LinkedBoard *board, const QString &lost);
    /** The board that it tells of. */
    const QString &layout() const { return m_layout; }
    /** What it says; empty while it is hidden. */
    QString said() const;

signals:
    void changesWanted(const QString &layout);
    void locateWanted(const QString &layout);
    /** The file shall be read again, or for the first time when it lies on another computer. */
    void retryWanted(const QString &layout);
    void dismissed(const QString &layout);

protected:
    void changeEvent(QEvent *event) override;

private:
    void drawSign();

    QLabel *m_sign;
    WrappedLabel *m_words, *m_more;
    QPushButton *m_changes, *m_locate, *m_retry;
    QString m_layout;
    bool m_isTrouble = false;
};
