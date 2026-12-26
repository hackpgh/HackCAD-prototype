/**
 * @file
 * The fields of Cut from stock in the properties (SCR-WOOD-02): what comes next, the stock, the grain, the name and the saw cut.
 */
#pragma once

#include "panel_status.h"
#include "tool_panel.h"

#include <QLatin1StringView>
#include <QList>
#include <QString>

#include <array>
#include <utility>

class Project;
class QFormLayout;
class QLabel;
class QLineEdit;
class QRadioButton;
struct ProjectStock;
struct Saw;

/** The panel of Cut from stock. The two sizes are typed beside the rectangle in the view, not here. */
class StockCutPanel : public ToolPanel, public PanelStatus {
    Q_OBJECT
public:
    explicit StockCutPanel(const Project &project, QWidget *parent = nullptr);

    /** Starts again: no name typed, no choice, no reason. */
    void reset();
    /** Shows the stock with its true thickness (UXR-WOOD-001 C2), or what to do while there is none. */
    void showStock(const ProjectStock *stock);
    /** Names the two choices of the grain by the sides of the part as people read them (R-WOOD-004 C2); empty for one not known yet. */
    void showSides(const QString &length, const QString &width);
    /** Checks a choice: `length`, `width`, or none when empty. */
    void showGrain(const QString &grain);
    /** Shows what the saw cuts away and how it goes with the grain (E5). */
    void showSaw(const Saw &saw);
    /** Marks what comes next: 1 the stock, 2 the outline, 3 the name. */
    void showStep(int now);
    /** The name of the part, as typed. */
    QString name() const;
    void setName(const QString &name);
    /** Whether somebody typed a name. */
    bool isNamed() const;
    /** A part that is there already gets no name here. */
    void showNaming(bool shown);
    /** Puts the focus on the grain. */
    void enter();
    /** Gives the parts their names of the screen while the panel shows. */
    void nameParts(bool named);

signals:
    /** Somebody chose a side for the grain: `length` or `width`. */
    void grainPicked(const QString &grain);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    const Project &m_project;
    std::array<QLabel *, 3> m_steps;
    QLabel *m_stock, *m_noGrain, *m_kerf, *m_sawGrain, *m_problem;
    QRadioButton *m_along, *m_across;
    QLineEdit *m_name;
    bool m_isNamed = false;
    QFormLayout *m_form = nullptr;
    QList<std::pair<QWidget *, QLatin1StringView>> m_parts;
};
