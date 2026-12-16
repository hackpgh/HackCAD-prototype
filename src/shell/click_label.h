/**
 * @file
 * A line of text that can be clicked.
 */
#pragma once

#include "short_label.h"

#include <QString>

/** A ShortLabel that may have a use: then it is underlined, has the hand as its pointer and can be reached and used with the keys. */
class ClickLabel : public ShortLabel {
    Q_OBJECT
public:
    using ShortLabel::ShortLabel;

    /** Says in the tooltip what a click does; empty when it does nothing. */
    void setUse(const QString &use);

signals:
    /** It was clicked, or Enter or Space was pressed on it. */
    void used();

protected:
    QString tip() const override;
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    QString m_use;
    bool m_isPressed = false;
};
