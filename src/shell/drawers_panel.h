/**
 * @file
 * The fields of the tool Drawers in the properties (DLG-WOOD-01 E4 to E7).
 */
#pragma once

#include "operation_panel_parts.h"
#include "panel_status.h"
#include "tool_panel.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include <utility>

class DrawerSection;
class Project;
class QButtonGroup;
class QComboBox;
class QFormLayout;
class QLabel;
class QPushButton;
class QSpinBox;
class WrappedLabel;

/**
 * The panel of the drawers of a cabinet: how many, how their heights are divided, the slides, and how the fronts meet the cabinet. The
 * section under them shows the gaps of the choice under the pointer. It changes nothing in the project.
 */
class DrawersPanel : public ToolPanel, public PanelStatus {
    Q_OBJECT
public:
    DrawersPanel(Project &project, QWidget *parent);

    /** Starts again: three drawers of the same height behind overlay fronts, on the longest slides that fit. */
    void reset();
    /** Shows the settings of drawers that are there. */
    void load(const QJsonObject &settings);
    /** Names the cabinet that gets the drawers; empty while none is picked. */
    void showCabinet(const QString &name);
    /** The slides that can be had, as commands take them; `parts` names the library part of each. */
    void offerSlides(const QList<QJsonObject> &slides, const QStringList &parts);
    /** Shows what the view `cabinet_preview` says. */
    void showPreview(const QJsonObject &preview);

    /** The settings for the command. Without slides of its own the core takes the longest that fit. */
    QJsonObject arguments() const;
    /** The slides that the core may choose from. */
    QJsonArray choices() const;
    DrawerSection &section() const { return *m_section; }
    /** A shorter pair that would fit; hidden while the chosen one does (S3). */
    QPushButton &shorter() const { return *m_shorter; }
    void enter();
    void nameParts(bool named);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QWidget *pictures(QButtonGroup &group, const QString &name, const QList<std::pair<QString, QString>> &choices);
    void fillSlides(const QJsonObject &chosen);
    void showSection();

    Project &m_project;
    QFormLayout *m_foot;
    QSpinBox *m_count;
    QButtonGroup *m_heights, *m_fronts;
    QComboBox *m_slides;
    DrawerSection *m_section;
    WrappedLabel *m_cabinet, *m_outcome;
    QLabel *m_problem;
    QPushButton *m_shorter;
    bool m_isThere = false;
    QList<QJsonObject> m_offered;
    QStringList m_offeredParts;
    QJsonObject m_own; ///< The slides that drawers which are there were made with.
    QJsonObject m_shorterSlides;
    QString m_gap;     ///< Of the slides, in words.
    QString m_pointed; ///< The kind of fronts under the pointer; empty for none.
    operation_panel::NamedParts m_parts;
};
