/**
 * @file
 * What the panels of the tools that make parts from the stock of the project have in common: Cabinet and Panel from boards. Mounting plate
 * and Reference board have the same groups of sizes, without a stock.
 */
#pragma once

#include "length_fields.h"
#include "operation_panel_parts.h"
#include "panel_status.h"
#include "tool_panel.h"

#include <QLatin1StringView>
#include <QString>

class Project;
class QFormLayout;
class QLabel;
class QPushButton;
class WrappedLabel;

/**
 * A panel with fields for sizes that names the stock its parts will be made of. While the project has none that suits, it says so, with a
 * button that opens the shelf. It changes nothing in the project.
 */
class StockedPanel : public ToolPanel, public PanelStatus {
    Q_OBJECT
public:
    const LengthFields &sizes() const { return m_sizes; }
    /** The button that opens the shelf with what is missing. */
    QPushButton &shelf() const { return *m_shelf; }
    /** Names its parts as the callouts of its screen while its tool is on. */
    void nameParts(bool named);
    /** Puts the focus in the first size. */
    void enter();

protected:
    /** @param sheet whether the parts are cut from a sheet, else from boards */
    StockedPanel(Project &project, QWidget *parent, bool sheet);

    LengthFields &lengths() { return m_sizes; }
    /** Adds a group of rows under a clause of the screen, and gives its form. */
    QFormLayout &addGroup(const QString &name, QLatin1StringView clause);
    /** Adds the line about the stock to a group; a panel without it has none. */
    void addStock(QFormLayout &group);
    /** Adds the reason, the button of the shelf, and OK and Cancel; the last call of the constructor of a panel. */
    void addFoot(QLatin1StringView prefix);
    /** Starts for a new part, or for one that is there and has its stock. */
    void showStep(bool isThere);
    /** Shows a refusal of the core, with the size that is to blame; `field` is `stock` when that is missing. */
    void showRefusal(const QString &problem, const QString &field);
    /**
     * Shares the height among the groups again after their texts have changed. Qt leaves that out when one text gets a line more and another
     * a line less: the height of all of them is then the same, and the second line of a text would be cut off.
     */
    void settle();

    Project &m_project;

private:
    const bool m_sheet;
    bool m_isThere = false;
    LengthFields m_sizes;
    QWidget *m_fields;
    QFormLayout *m_form;
    QFormLayout *m_foot = nullptr;
    WrappedLabel *m_stock;
    QFormLayout *m_stockGroup = nullptr;
    QLabel *m_problem;
    QPushButton *m_shelf;
    operation_panel::NamedParts m_parts;
};
