/**
 * @file
 * The button at the right end of the Model toolbar that shows or hides the pictures of the tools (SCR-SHELL-05.E5).
 */
#pragma once

#include "compact_button.h"

#include <QSize>
#include <QString>
#include <QToolButton>

/**
 * A small flat button with its words, "Show tool pictures" or "Hide tool pictures". Where the tools need its room it shows a
 * small picture of a card instead, and its words lead the tooltip; it says them to screen readers in both forms. Its smallest
 * width is always that of the picture, so that the words never make the window wider.
 */
class PictureToggle : public CompactButton<QToolButton> {
    Q_OBJECT
public:
    explicit PictureToggle(QWidget *parent = nullptr);

    /** Sets its words, and what the tooltip says about them. */
    void say(const QString &words, const QString &tip);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QSize compactSize() const;
};
