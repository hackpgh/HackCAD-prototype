/**
 * @file
 * One of a few buttons beside each other of which one is on.
 */
#pragma once

#include "compact_button.h"

#include <QPushButton>
#include <QSize>
#include <QString>

/**
 * A button that stays down while it is on. It has a bar along its foot then, because a pressed button alone is hard to tell in the dark
 * themes. It may have shorter words for a crowded row: compact, it shows them, its tooltip begins with its words, and screen readers still
 * hear its words. It is as wide as the words it shows at least: whoever holds the row decides between the two forms.
 */
class ChoiceButton : public CompactButton<QPushButton> {
    Q_OBJECT
public:
    explicit ChoiceButton(const QString &text, QWidget *parent = nullptr);

    /** Sets the shorter words, and what the tooltip says about the button. */
    void setShortText(const QString &words, const QString &tip);
    /** Lets it be hardly wider than its words, for a panel in which the usual least width of a button leaves no room for all in a row. */
    void beNarrow();
    /** The words it shows. */
    QString shownText() const { return isCompact() ? m_short : text(); }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    /** Its compact form shows the shorter words, when it has them. */
    bool hasCompactForm() const override { return !m_short.isEmpty(); }
    void paintEvent(QPaintEvent *event) override;

private:
    /** Its size with these words on it, as QPushButton measures its own. */
    QSize sizeWith(const QString &words) const;

    QString m_short;
    bool m_isNarrow = false;
};
