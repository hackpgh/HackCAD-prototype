/**
 * @file
 * Joining two placed parts: the panel "Joint" and the view together (DLG-ASM-01, R-ASM-004, R-ASM-005).
 */
#pragma once

#include "apart_reader.h"
#include "assembly_mates.h"
#include "ghosts.h"
#include "mate_panel.h"
#include "placement.h"
#include "scene.h"
#include "view_layer.h"
#include "workspace_mode.h"

#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QPointF>
#include <QString>
#include <QStringList>
#include <QVariantAnimation>

#include <array>
#include <functional>
#include <optional>

class AssemblyWork;
class Project;
class Viewport;

/**
 * Makes a joint between two parts of the open sub-assembly, or changes one. The first click in the view picks the part that moves, the
 * next what it moves on; a part chosen in the tree is taken as a whole. With both it shows the parts as the joint would put them and
 * has the moving one sway once through a tenth of its range, or only shows an arrow when the system asks for no motion (S2). Nothing in
 * the project changes before OK. A joint that contradicts others says which, and the parts stay where they are (S3).
 */
class MateMode : public QObject, public WorkspaceMode, public ViewLayer {
    Q_OBJECT
public:
    /** Builds its panel into the host; `work` must live longer. */
    MateMode(const ModeHost &host, AssemblyWork &work, QObject *parent);
    ~MateMode() override;

    MatePanel &panel() const { return *m_panel; }
    /** Opens the panel for what is chosen: its own joint when it has one that somebody made, else a new one. */
    void openForChosen();
    /** Opens the panel for a new joint of the instance at a path, or of none yet. */
    void open(const QString &moving = {});
    /** Opens the panel for a joint that is there. */
    void edit(const QString &mate);
    /** Closes the panel; the parts are shown as they stand. */
    void close();
    /** Makes or changes the joint, and closes; false when it cannot be, which the panel then says. */
    bool accept();
    /** The same, and one like it for each of the other chosen parts (E5). */
    bool acceptForAll();
    bool isInUse() const { return m_isOpen; }
    /** Whether the core is still working out how the parts would stand. */
    bool isTrying() const { return m_trial.isRunning(); }
    /** Whether the moving part sways just now. */
    bool isSwaying() const { return m_sway.state() == QAbstractAnimation::Running; }
    /** Asks in another way whether the system wants no motion, for the tests. */
    void setWantsNoMotion(std::function<bool()> asks) { m_wantsNoMotion = std::move(asks); }

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override { return m_isOpen; }
    std::optional<QString> name() const override;
    std::optional<QString> properties() const override;
    bool wantsEscape() const override { return m_isOpen; }
    void escape() override { close(); }

    void draw(render::View &view, const ViewColours &colours) override;
    void hover(const std::optional<QPointF> &at) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool click(const QPointF &at) override;
    bool box(const render::Rectangle &, bool) override { return isShown(); }
    bool key(QKeyEvent &event) override;

signals:
    /** The panel opened or closed. */
    void openChanged();

private:
    /** What is lit up for one end. */
    using Lit = std::optional<render::Item>;

    void start(const QString &mate, const QString &moving);
    void take(const QPointF &at);
    void takeWhole(const QString &path);
    void put(const QString &path, QJsonObject pick, const QString &words, const QString &sort, const Lit &lit);
    void tryIt();
    void show(const QJsonObject &answer);
    void sway();
    void swayTo(double part);
    void follow();
    bool make(const QString &group, bool isForAll);
    QJsonObject arguments() const;
    QString nameAt(const QString &path) const;
    /** The same with what was picked on it, for a joint that is changed: "Rail · edge". */
    QString pickedOn(const MateList::End &end) const;
    render::Lines axisLines(double pixel) const;

    Project &m_project;
    AssemblyWork &m_work;
    Viewport &m_view;
    MatePanel *m_panel;
    std::function<bool(bool)> m_openProperties;
    bool m_isOpen = false, m_opened = false; ///< Whether it opened the properties over a narrow window.
    QString m_mate;                          ///< The joint that is changed; empty for a new one.
    QStringList m_others;                    ///< The IDs of the other chosen parts.
    std::array<QJsonObject, 2> m_loaded;     ///< What the joint was made of.
    std::array<Lit, 2> m_lit;
    Lit m_hovered;
    std::optional<MateList::Mate> m_tried; ///< The joint as it would be.
    QHash<QString, render::Placement> m_placed;
    QString m_conflict;                    ///< The joint that this one contradicts.
    QString m_swayed;                      ///< For which type and picks the part swayed already.
    QVariantAnimation m_sway;
    std::function<bool()> m_wantsNoMotion;
    ApartReader m_trial; ///< Last, so that it ends first.
};
