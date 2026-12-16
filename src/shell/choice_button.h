/**
 * @file
 * One of a few buttons beside each other of which one is on.
 */
#pragma once

#include <QPushButton>

/** A button that stays down while it is on. It has a bar along its foot then, because a pressed button alone is hard to tell in the dark themes. */
class ChoiceButton : public QPushButton {
    Q_OBJECT
public:
    explicit ChoiceButton(const QString &text, QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
};
