/**
 * @file
 * Publish as template (DLG-LIB-01, R-LIB-009): a part of the project goes to the space library or the member's own, with the
 * settings others may change, their labels and limits, and named sizes, each built beside the window before Publish is on.
 */
#pragma once

#include "latest_job.h"

#include <QDialog>
#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QStringList>

#include <memory>
#include <optional>

class LibraryRail;
class Project;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QRadioButton;
class QTableWidget;
class QTableWidgetItem;
class SteadyScrollArea;
struct hc_apart;

/**
 * The part (when the project has more than one), the library (E2), name, shelf and tags (E1), the settings others may change (E3),
 * the sizes, each with a tick or a red mark (E4), where the dimensions come from (E7), and Publish, "Send for approval" when the
 * space asks for it (E9). It reads the template beside the window after each change and never changes the project (R-LIB-009 C7):
 * the template goes to the library through the rail, which reads the library again. Snap points (E5), the cut into a host (E6)
 * and the picture (E8) come in a later version.
 */
class PublishDialog : public QDialog {
    Q_OBJECT
public:
    /** Both must live longer. */
    PublishDialog(const Project &project, LibraryRail &rail, QWidget *parent = nullptr);

    /** Whether the template is still being read and its sizes built. */
    bool isBuilding() const { return m_building.isRunning(); }

signals:
    /** The link to the Parameters panel was clicked (S1). */
    void parametersWanted();

private:
    /** One named size: its name and a formula for some of the settings. */
    struct Size {
        QString name;
        QHash<QString, QString> values;
    };
    /** One reading of the template, and which one it is. */
    struct Asked {
        int number = 0;
        std::shared_ptr<hc_apart> apart;
    };

    QWidget *makeTarget();
    QWidget *makeSettings();
    QWidget *makeSizes();
    QWidget *makeLater();
    void ask();
    void take(const QJsonObject &view);
    void showSettings(const QJsonArray &parameters);
    void showSizes();
    void showState();
    void showLock(int row);
    void settingChanged(QTableWidgetItem *item);
    void sizeChanged(QTableWidgetItem *item);
    void publish();
    void published(const QJsonObject &change, const QString &refusal, const QJsonObject &answer);
    QStringList openSettings() const;
    QJsonObject arguments() const;
    /** Who has a part of the template's name or ID where it goes, other than the member (S3); `mine` when the member has one. */
    std::optional<QString> takenBy(bool &mine) const;
    bool toSpace() const;
    QSize wantedSize() const;

    const Project &m_project;
    LibraryRail &m_rail;
    QComboBox *m_part, *m_shelf;
    QLabel *m_partLabel;
    QRadioButton *m_mine, *m_space;
    QLabel *m_readOnly, *m_noParameters, *m_taken, *m_problem, *m_result;
    QLineEdit *m_name, *m_tags, *m_source;
    QTableWidget *m_settings, *m_sizes;
    QPushButton *m_removeSize, *m_publish, *m_close;
    QWidget *m_content = nullptr;
    SteadyScrollArea *m_scroll = nullptr;
    QList<Size> m_sizeRows;
    QHash<QString, QString> m_formulas; ///< The formula of each parameter of the part, which a new size starts with.
    QJsonObject m_view;                 ///< The template as read last.
    QString m_sent;                     ///< The file sent to be published, until the rail says how that went.
    bool m_named = false;               ///< The name was typed, so it no longer follows the part's.
    int m_asked = 0;
    LatestJob<Asked, std::optional<QByteArray>> m_building; // last: destroyed first
};
