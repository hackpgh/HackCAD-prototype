/**
 * @file
 * What the tools Wiring and Pin map have in common: a table under the view, a panel in Properties, and the presets (SCR-ELEC-06, SCR-ELEC-07).
 */
#pragma once

#include "table_below.h"
#include "workspace_mode.h"

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QTimer>

#include <optional>

class PresetRow;
class QTableWidget;

/** A tool that shows a view of the circuit for as long as it is active. Esc, another tool and another workspace put it away. */
class CircuitTool : public QObject, public WorkspaceMode {
    Q_OBJECT
public:
    bool isShown() const { return m_below.isShown(); }
    PresetRow &presets() const { return m_presets; }
    QTableWidget &table() const { return m_table; }
    /** The table with its title and the words on the right of it. */
    const TableBelow &below() const { return m_below; }

    std::optional<QString> name() const override;
    std::optional<QString> properties() const override;
    bool wantsEscape() const override { return isShown(); }
    void escape() override;
    void projectStarted() override { end(); }
    void workspaceLeft() override { end(); }

protected:
    /** Takes over the table and the panel, which holds the presets. A subclass calls start() last in its constructor. */
    CircuitTool(const ModeHost &host, const QString &id, const QString &title, QTableWidget *table, PresetRow &presets, QWidget *panel);

    /** Makes the tool work and joins the list. */
    void start();
    /** Whether something of this tool is still to be read. */
    bool awaits() const;
    /** Reads the circuit again; called when the tool opens and after each change. */
    virtual void read() = 0;
    /** The tool opened, before it reads, or it closed. */
    virtual void turned(bool isOpen) = 0;
    /** Changes the circuit; false when the core refuses, and problem() says why. Commands with the same group are undone together. */
    bool execute(const QString &type, const QJsonObject &args, const QString &group = {});
    /** What the core said last, for people. */
    QString problem() const;

    const ModeHost m_host;

private:
    void open();
    void close();
    void end();

    const QString m_id, m_title;
    QTableWidget &m_table;
    PresetRow &m_presets;
    TableBelow m_below;
    QTimer m_soon; ///< Several changes in a row are read once.
};
