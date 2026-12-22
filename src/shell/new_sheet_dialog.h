/**
 * @file
 * The dialog New sheet (DLG-DRAW-01): what to draw, on which paper, in which projection and template, with a preview.
 */
#pragma once

#include "latest_job.h"

#include <QByteArray>
#include <QDialog>
#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <memory>
#include <optional>

class Project;
class QButtonGroup;
class QLabel;
class QListWidget;
class QPushButton;
class QRadioButton;
class SheetPreview;
struct hc_apart;

/**
 * Asks where the views of a new sheet go (R-DRW-001), beside the window, each time a choice changes, and shows them as grey boxes
 * at the scale they fit. The paper, the projection and the template begin as the units and the type of the project choose them
 * (C7). Create sheet adds the sheet as the last plan placed it; it is disabled while there is nothing to draw (S1) or the views do
 * not fit (S2).
 */
class NewSheetDialog : public QDialog {
    Q_OBJECT
public:
    /** @param chosen the parts to draw at first, such as those selected in Model; all parts when empty */
    NewSheetDialog(Project &project, const QStringList &chosen, QWidget *parent = nullptr);

    /** The sheet that Create sheet added; empty until then. */
    const QString &created() const { return m_created; }
    /** Whether a plan is being read. */
    bool isPlanning() const { return m_planning.isRunning(); }

    void accept() override;

private:
    struct Asked {
        quint64 number = 0;
        std::shared_ptr<hc_apart> apart;
    };

    QWidget *makeParts(const QStringList &chosen);
    QWidget *makeSheet();
    QWidget *makeProjection();
    QWidget *makeTemplate();
    QWidget *makePreview();
    QJsonObject wish() const;
    void plan();
    void showPlan(const QJsonObject &plan);
    void showDefaults(const QJsonObject &defaults);

    Project &m_project;
    QListWidget *m_parts = nullptr;
    QListWidget *m_sizes = nullptr;
    QRadioButton *m_landscape = nullptr, *m_portrait = nullptr;
    QButtonGroup *m_projection = nullptr, *m_layout = nullptr;
    QLabel *m_scale = nullptr, *m_message = nullptr;
    QPushButton *m_next = nullptr, *m_create = nullptr;
    SheetPreview *m_preview = nullptr;
    QJsonObject m_plan;            ///< The last plan read.
    bool m_hasDefaults = false;    ///< The choices took the project's defaults.
    quint64 m_asked = 0;           ///< The number of the latest plan asked for.
    QString m_created;
    LatestJob<Asked, std::optional<QByteArray>> m_planning; ///< Last, so that its thread ends before the rest goes.
};
