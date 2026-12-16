/**
 * @file
 * The names that a text field offers while one is being typed.
 */
#pragma once

#include "parameters.h"

#include <QListWidget>

#include <functional>

class QLineEdit;

/**
 * The parameters whose names match the word before the cursor of a line, with their values, SCR-PARAM-02.E2. Those that begin with
 * it come first, then those that have it anywhere. The line keeps the focus and gives pressed() its keys.
 */
class NameList : public QListWidget {
    Q_OBJECT
public:
    /**
     * @param line gets the names, and must live longer; often it belongs to the same parent
     * @param names gives those that a formula in the line can use
     */
    NameList(QLineEdit &line, std::function<QList<NameShown>()> names, QWidget *parent);

    /** Lists what matches now, or hides. */
    void offer();
    /** Deals with ↓, ↑, Tab, Enter and Esc while names are offered; false when the key is for the line. */
    bool pressed(int key);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    /** A name was put into the line. */
    void inserted();

private:
    void insert();
    void follow();

    QLineEdit &m_line;
    std::function<QList<NameShown>()> m_names;
};
