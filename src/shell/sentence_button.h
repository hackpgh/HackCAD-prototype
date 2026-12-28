/**
 * @file
 * A button whose words go on in a second line where its place is narrow, as at a large interface scale (R-APP-026 C1).
 */
#pragma once

#include <QPushButton>
#include <QSize>

/** A button with as many lines of text as it needs, as it says all that it does. */
class SentenceButton : public QPushButton {
    Q_OBJECT
public:
    SentenceButton();

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int width) const override;

protected:
    void changeEvent(QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    int arrowRoom() const;
};
