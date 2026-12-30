/**
 * @file
 * Links joints with each other, and drives them by hand or as their motor does (R-MOT-001, R-MOT-002, SCR-MOTION-02).
 */
#pragma once

#include "joint_drive.h"
#include "link_panel.h"
#include "workspace_mode.h"

#include <QJsonObject>
#include <QObject>
#include <QString>

#include <functional>
#include <optional>

class AssemblyWork;
class Project;

/**
 * Shows the panel of a link, or of the motor of a joint. A new link is tried with each change, so that the panel says its ratio, or why
 * the joints cannot be linked (S3), before OK adds it; of a link that is there each change counts at once. While the panel is open the
 * handle turns the joint that drives, and the parts follow in the view.
 */
class LinkMode : public QObject, public WorkspaceMode {
    Q_OBJECT
public:
    /** Builds its panel into the host; `work` must live longer. */
    LinkMode(const ModeHost &host, AssemblyWork &work, QObject *parent);
    ~LinkMode() override;

    LinkPanel &panel() const { return *m_panel; }
    JointDrive &motion() const { return *m_motion; }
    /** Opens the panel for a new link of a kind, between the joints that fit best. */
    void open(const QString &kind);
    /** Opens the panel for a link that is there. */
    void edit(const QString &link);
    /** Opens the panel for the motor of a joint; an empty ID is that of the chosen part, or the first that can turn or slide. */
    void drive(const QString &mate = {});
    /** Closes the panel; a joint that moves just then stays as it stood before. */
    void close();
    /** Adds the new link, whose panel stays open; false when it cannot be. */
    bool accept();
    bool isInUse() const { return m_shows != Shows::nothing; }

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override { return isInUse(); }
    std::optional<QString> name() const override;
    std::optional<QString> properties() const override;
    bool wantsEscape() const override { return isInUse(); }
    void escape() override;

signals:
    /** The panel opened or closed. */
    void openChanged();

private:
    enum class Shows { nothing, newLink, link, motor };

    void begin(Shows shows);
    void show();
    void tryIt();
    void showDrive();
    void follow();
    void take(const QJsonObject &changes);
    void moveTo(double value, const QString &group);
    void change(const QString &type, const QJsonObject &args, const QString &group = {});
    void setSpeed(const QJsonObject &args);
    QList<LinkPanel::Joint> joints(bool isDriven) const;

    Project &m_project;
    AssemblyWork &m_work;
    LinkPanel *m_panel;
    JointDrive *m_motion;
    std::function<bool(bool)> m_openProperties;
    Shows m_shows = Shows::nothing;
    bool m_opened = false;  ///< Whether it opened the properties over a narrow window.
    QString m_link, m_mate; ///< The link that is shown, and the joint that the handle turns.
    QJsonObject m_new;      ///< The new link, as add_link takes it.
    LinkList::Link m_tried; ///< It as it would be.
    QString m_why;          ///< What stopped the joint last.
};
