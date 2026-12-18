/**
 * @file
 * One of a few buttons beside each other of which one is on.
 */
#pragma once

#include <QPushButton>
#include <QSize>
#include <QString>

/**
 * A button that stays down while it is on. It has a bar along its foot then, because a pressed button alone is hard to tell in the dark
 * themes. It may have shorter words for a crowded row: compact, it shows them, its tooltip begins with its words, and screen readers still
 * hear its words. It is as wide as the words it shows at least: whoever holds the row decides between the two forms.
 */
class ChoiceButton : public QPushButton {
    Q_OBJECT
public:
    explicit ChoiceButton(const QString &text, QWidget *parent = nullptr);

    /** Sets the shorter words, and what the tooltip says about the button. */
    void setShortText(const QString &words, const QString &tip);
    /** Shows the shorter words instead of its words, or its words; the size and the tooltip follow. */
    void setCompact(bool compact);
    /** Whether it shows the shorter words. */
    bool isCompact() const { return m_compact; }
    /** The words it shows. */
    QString shownText() const { return m_compact ? m_short : text(); }
    /** How wide it is with its words. */
    int fullWidth() const { return QPushButton::sizeHint().width(); }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    /** Its size with these words on it, as QPushButton measures its own. */
    QSize sizeWith(const QString &words) const;
    void useTip();

    QString m_short, m_tip;
    bool m_compact = false;
};
