/**
 * @file
 * The card of a tool that shows when the pointer rests on its button while the toolbar shows names only (R-TYPE-011 C2, SCR-SHELL-05.I4).
 */
#pragma once

#include <QFrame>
#include <QSize>

class QLabel;
class ToolButton;

/**
 * SCR-SHELL-05.E3 as a card under a button, I4: the tool's picture, larger than on the bar, its name, what it does in three to five
 * words, the key that starts it, and why it cannot be used now where that is so. It has the properties `tool`, `picture`, `brief`
 * and `key` for those who test it.
 */
class ToolCard : public QFrame {
    Q_OBJECT
public:
    /** The size of the picture, at 100 %. */
    static constexpr QSize PICTURE{112, 80};

    /** A hidden card. */
    explicit ToolCard(QWidget *parent);

    /** Shows the card of the tool of a button under it, or above it where there is no room below. */
    void showFor(const ToolButton &button);

private:
    QWidget *m_picture;
    QLabel *m_name, *m_brief, *m_key, *m_why;
};
