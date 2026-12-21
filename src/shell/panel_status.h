/**
 * @file
 * What the panels of the tools that add one step have in common at their foot: the red line that says why the step cannot be added,
 * the amber one for what is worth a look, and OK turned on or off.
 */
#pragma once

#include <QString>

class QFormLayout;
class QLabel;
class QPushButton;
class QWidget;

/**
 * The foot of a panel of a model tool. A panel derives from it and calls attachStatus() once its problem row, its warning row and OK
 * are built; whoever has the panel then shows why the step cannot be added and turns OK on or off.
 */
class PanelStatus {
public:
    /** Shows why the step cannot be added; an empty text takes it away. */
    void refuse(const QString &reason);
    QString problem() const;
    /** Shows in amber what is worth a look though the step can be added; empty takes it away. Does nothing in a panel with no such row. */
    void warn(const QString &words);
    QString warning() const;
    /** Turns OK on or off: off while the ghost is red. */
    void setAcceptable(bool acceptable);
    bool isAcceptable() const;

protected:
    PanelStatus() = default;
    ~PanelStatus() = default;
    PanelStatus(const PanelStatus &) = delete;
    PanelStatus &operator=(const PanelStatus &) = delete;

    /** Says which rows of `form` and which button of `panel` are these; `warning` is null for a panel with no amber row. */
    void attachStatus(QWidget &panel, QFormLayout &form, QLabel &problem, QLabel *warning, QPushButton &ok);

private:
    QWidget *m_statusPanel = nullptr;
    QFormLayout *m_statusForm = nullptr;
    QLabel *m_statusProblem = nullptr, *m_statusWarning = nullptr;
    QPushButton *m_statusOk = nullptr;
};
