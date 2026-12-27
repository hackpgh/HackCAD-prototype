/**
 * @file
 * The panels of the cabinet that is selected, in the properties: DLG-WOOD-01 E3, I2 and I3.
 */
#pragma once

#include "cabinets.h"
#include "view_layer.h"

#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QWidget>

class ModelTree;
class Project;
class QComboBox;
class QFormLayout;
class QLabel;
class QPushButton;
class QVBoxLayout;
class Selection;
class StepEdit;
class ToolRegister;
class ValueField;
class Viewport;
struct ModeHost;

/**
 * The list of the panels, each with Edit joint and Edit panel, and under it the sheet and the front edge of the panel that is edited. It
 * only shows and tells what was pressed.
 */
class CabinetSection : public QWidget {
    Q_OBJECT
public:
    explicit CabinetSection(Project &project);

    /** Shows a cabinet; with the part of a drawer that is selected, that has a row too. */
    void showCabinet(const Cabinet &cabinet, const CabinetPart *drawerPart);
    /** Opens the sizes of a panel under the list; empty closes them. */
    void edit(const QString &feature);
    /** The panel whose sizes are open; empty for none. */
    const QString &edited() const { return m_edited; }
    /** The body of the row under the pointer or with the focus; empty for none. */
    const QString &pointed() const { return m_pointed; }
    /** The row of a panel; null for none. */
    QWidget *row(const QString &role) const;
    QComboBox &sheet() const { return *m_sheet; }
    ValueField &offset() const { return *m_offset; }

signals:
    void pointedChanged();
    void jointWanted(const QString &joint);
    void panelWanted(const QString &feature);
    void sizesWanted();
    void drawersWanted();
    void sheetsWanted();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct Row {
        CabinetPart part;
        QWidget *row;
    };
    void addRow(const CabinetPart &part);
    void point(const QString &body);
    void fill();
    void send(const QJsonObject &changes);
    void sendNext();
    const CabinetPart *editedPart() const;

    Project &m_project;
    QLabel *m_name, *m_heading, *m_size, *m_problem;
    QVBoxLayout *m_list;
    QPushButton *m_drawers;
    QWidget *m_panel;
    QFormLayout *m_form;
    QComboBox *m_sheet;
    ValueField *m_offset;
    QList<Row> m_rows;
    QString m_shown; ///< What the rows show, to build them again only when that changed.
    QString m_edited, m_pointed;
    QList<QJsonObject> m_waiting; ///< Changes that came while the model was rebuilt, in their order.
};

/** Shows the list while a part of a cabinet is selected and no tool is on, and marks the panel of the row under the pointer. */
class CabinetFacts : public QObject, public ViewLayer {
    Q_OBJECT
public:
    explicit CabinetFacts(const ModeHost &host);
    ~CabinetFacts() override;

    CabinetSection &section() const { return *m_section; }

    void draw(render::View &view, const ViewColours &colours) override;

private:
    void show();
    bool openPanel(const QString &feature);

    Project &m_project;
    Selection &m_selection;
    ToolRegister &m_tools;
    Viewport &m_viewport;
    ModelTree &m_tree;
    QPointer<CabinetSection> m_section; ///< The layout of the properties owns it.
    Cabinet m_shown;
};
