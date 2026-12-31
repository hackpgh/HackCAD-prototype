/**
 * @file
 * The tool Wiring in the properties (SCR-ELEC-06).
 */
#pragma once

#include "loose_wires.h"
#include "widget_forwards.h"

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QWidget>

class CablePanel;
class LengthField;
class PresetRow;
class Project;
class Settings;
class WrappedLabel;

/** The presets, the pin list, the pins by name, and the length of the connection that is chosen in the table. It changes nothing itself. */
class WiringPanel : public QWidget {
    Q_OBJECT
public:
    WiringPanel(Project &project, Settings &settings);

    CablePanel &cable() const { return *m_cable; }
    PresetRow &presets() const { return *m_presets; }
    /** The pins that From and To offer; what is chosen stays. */
    void showPins(const QList<LooseWires::Pin> &pins);
    /** Shows the pin that was picked first, or none. */
    void showFirst(const QString &pin);
    /** Shows a row of the wiring list, or an empty one for none. */
    void showConnection(const QJsonObject &row);
    /** Says why something was refused; empty takes it away. */
    void tellProblem(const QString &problem);

signals:
    void pasteWanted();
    void connectWanted(const QString &from, const QString &to);
    void lengthTyped(double length);
    void lengthCleared();
    void deleteWanted();

private:
    void offer();

    PresetRow *m_presets;
    CablePanel *m_cable;
    QComboBox *m_from, *m_to;
    QPushButton *m_connect, *m_clear;
    WrappedLabel *m_problem;
    QWidget *m_chosen;
    WrappedLabel *m_name;
    LengthField *m_length;
    QLabel *m_typed;
};
