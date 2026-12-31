/**
 * @file
 * The tool Wiring: the list of the wires between parts (SCR-ELEC-06, R-ELEC-031, R-ELEC-033).
 */
#pragma once

#include "circuit_tool.h"
#include "loose_wires.h"
#include "paste_pins_dialog.h"
#include "status_block.h"

#include <QPointer>

class QEvent;
class WiringPanel;

/** Shows the wiring list under the view, and joins the pins that are clicked in it. */
class WiringMode : public CircuitTool {
    Q_OBJECT
public:
    /** Builds the wires of the view too, which stay when the tool ends. */
    explicit WiringMode(const ModeHost &host);

    LooseWires &wires() const { return *m_wires; }
    WiringPanel &panel() const { return *m_panel; }
    /** The dialog Paste pin list, while it is open. */
    PastePinsDialog *dialog() const { return m_dialog; }
    bool isReading() const { return awaits() || m_wires->isReading(); }

    std::optional<QString> hint() const override;

protected:
    void read() override;
    void turned(bool isOpen) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    WiringMode(const ModeHost &host, WiringPanel *panel);
    void show();
    void showRow();
    void pick(const QString &pin);
    void join(const QString &from, const QString &to);
    void remove();
    void paste();
    QList<StatusBlock::Count> toRoute() const;
    /** The row of the list that is chosen in the table; empty when none is. */
    QJsonObject chosen() const;

    LooseWires *m_wires;
    WiringPanel *m_panel;
    QPointer<PastePinsDialog> m_dialog;
    QString m_first;                 ///< The pin that was clicked first.
    QString m_chosenFrom, m_chosenTo; ///< Of the chosen row, which keeps its place when the list is read again.
};
