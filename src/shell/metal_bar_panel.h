/**
 * @file
 * The panel of a bar of metal: what it is cut from, how long it is, and of a plate how wide (SCR-MACH-01).
 */
#pragma once

#include "length_fields.h"
#include "panel_status.h"
#include "tool_panel.h"

#include <QJsonObject>
#include <QString>

class Project;
class QFormLayout;
class QLabel;
class ValueField;
struct StockFacts;

/**
 * The panel of the tool Metal bar: the size as its heading and the alloy under it, the length (SCR-MACH-01 E4), of a plate the width too,
 * why no part can be made, and OK and Cancel. It changes nothing in the project.
 */
class MetalBarPanel : public ToolPanel, public PanelStatus {
    Q_OBJECT
public:
    MetalBarPanel(Project &project, QWidget *parent);

    /** Starts again: no stock, and the sizes that a new part begins with. */
    void reset();
    /** Shows the settings of a part that is opened again. */
    void load(const QJsonObject &settings, const QJsonObject &formulas);
    /** Shows what the part is made of; null for nothing yet. */
    void showStock(const StockFacts *stock);

    /** What is not typed yet, in words; empty when nothing is missing. */
    QString missing() const;
    /** The sizes as add_stock_bar takes them, with the parameters that have to be made for them. */
    QJsonObject sizes() const;
    /** Puts what was typed to use; false, with the focus on it, when a field has no value. */
    bool read();
    /** A reason of the core as this panel says it. */
    static QString inWords(const QString &reason);
    /** Marks the field that such a reason is about (S2). */
    void showUnfit(const QString &reason);
    /** Puts the focus on the length, all of it selected, so that typing replaces it (I1). */
    void enter() const { m_length.enterFirst(); }
    /** Gives the row of the length its name of SCR-MACH-01 while the tool is on, and takes it away when it ends. */
    void nameParts(bool named);

    ValueField &length() const { return *m_length.field(QStringLiteral("length")); }
    ValueField &width() const { return *m_width.field(QStringLiteral("width")); }

private:
    LengthFields m_length, m_width; ///< Apart, as only a plate has the second.
    QLabel *m_heading, *m_alloy, *m_problem;
    QFormLayout *m_form = nullptr;
    bool m_isPlate = false;
};
