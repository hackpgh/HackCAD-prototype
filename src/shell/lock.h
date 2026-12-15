/**
 * @file
 * The padlock beside what cannot be changed here.
 */
#pragma once

#include <QIcon>
#include <QWidget>

/** A padlock in the colour of the less important text. */
class Lock : public QWidget {
public:
    Lock();

protected:
    void paintEvent(QPaintEvent *event) override;
};

/** The size of a padlock at 100 %. */
inline constexpr QSize LOCK_SIZE(12, 14);

/** The same padlock for a row of a list, as large as the interface is now and sharp on the screen of a widget. */
QIcon lockIcon(const QWidget &shownOn);
