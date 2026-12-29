/**
 * @file
 * The properties of the tool Mark as machined (SCR-MACH-04).
 */
#pragma once

#include "panel_status.h"
#include "tool_panel.h"

#include <QList>
#include <QString>

#include <cstdint>

class FinishChoice;
class QFormLayout;
class QLabel;
class QPushButton;
class QTreeWidget;

/** A row of the list of machined faces. */
struct MachinedFace {
    QString id;     ///< Of its mark; empty for a face that is only picked.
    QString name;   ///< Such as "Plate · end of Extrude 1".
    double finish = 0;
    QString note;   ///< Why the mark needs a look; empty while its face is there.
    QString body;   ///< That holds the face; empty when it is gone.
    QList<std::uint32_t> faces; ///< Its numbers in the body, several when the face was divided.
    bool isPicked = false; ///< OK gives it the chosen finish.

    bool operator==(const MachinedFace &) const = default;
};

/** The finish and the list of the machined faces. It changes nothing in the project: its owner sends the commands. */
class MachinedPanel : public ToolPanel, public PanelStatus {
    Q_OBJECT
public:
    explicit MachinedPanel(QWidget *parent = nullptr);

    /** Shows the faces that are marked and those that are picked. */
    void showFaces(const QList<MachinedFace> &faces);
    const QList<MachinedFace> &faces() const { return m_faces; }
    /** The finish of E1. */
    FinishChoice &finish() const { return *m_finish; }
    /** The names of the clauses of SCR-MACH-04, while its tool is on. */
    void nameParts(bool named);

signals:
    /** The pointer or the keys are on a row; -1 on none. */
    void rowShown(int row);
    /** A row was clicked, or Enter pressed on it. */
    void rowPicked(int row);
    /** The mark of a row is to go. */
    void removeWanted(int row);

protected:
    bool eventFilter(QObject *object, QEvent *event) override;

private:
    int current() const;
    void remove();

    QList<MachinedFace> m_faces;
    FinishChoice *m_finish;
    QTreeWidget *m_list;
    QPushButton *m_remove;
    QLabel *m_none, *m_problem;
    QFormLayout *m_form;
};
