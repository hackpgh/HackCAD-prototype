/**
 * @file
 * The window the app opens with.
 */
#pragma once

#include <QMainWindow>

/** Shows the app's name, and nothing else yet. */
class StartWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit StartWindow(QWidget *parent = nullptr);
};
