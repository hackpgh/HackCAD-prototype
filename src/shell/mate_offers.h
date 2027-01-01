/**
 * @file
 * The joints that are offered for a library part dropped on a placed one (SCR-ASM-01.E5, R-ASM-006 C1 to C5).
 */
#pragma once

#include "apart_reader.h"
#include "placement.h"
#include "print_meshes.h"
#include "renderer.h"
#include "scene.h"
#include "view_layer.h"
#include "workspace_mode.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QPointF>
#include <QString>

#include <memory>
#include <optional>

class AssemblyWork;
class MateKeeping;
class Project;
class Viewport;

/**
 * Inserts the dropped part where it was let go, and has the core look for what fits under the pointer. The first offer is shown at
 * once: Enter takes it, Tab goes to the next, Esc leaves the part where it was dropped, without a joint. Any other work in the assembly
 * does that too. Only what is accepted moves the part and cuts holes.
 */
class MateOffers : public QObject, public WorkspaceMode, public ViewLayer {
    Q_OBJECT
public:
    /** Everything given must live longer. */
    MateOffers(const ModeHost &host, AssemblyWork &work, MateKeeping &keeping, QObject *parent);
    ~MateOffers() override;

    /** Places a library part, given what insert_part would get, at a place in the project; `at` is where the pointer is. */
    bool drop(const QJsonObject &libraryPart, const print_meshes::Placement &place, const QPointF &at);
    /** Whether it still looks for what fits. */
    bool isLooking() const { return m_isLooking; }
    /** How many offers there are, and which one is shown. */
    int count() const { return int(m_offers.size()); }
    int current() const { return m_current; }
    /** Takes the offer that is shown; false when there is none or the core refuses. */
    bool accept();
    /** Shows the next offer; after the last comes the first. */
    void next();
    /** Leaves the part where it was dropped. */
    void leave();

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override { return count() > 0; }
    bool wantsEscape() const override { return isLooking() || count() > 0; }
    void escape() override { leave(); }

    void draw(render::View &view, const ViewColours &colours) override;
    bool key(QKeyEvent &event) override;

signals:
    /** The offers for a dropped part are over, taken or not. */
    void ended(const QString &instance);

private:
    void look();
    void follow();
    void take(const QJsonObject &answer);
    void show();
    void end();
    QString words() const;

    Project &m_project;
    AssemblyWork &m_work;
    MateKeeping &m_keeping;
    Viewport &m_view;
    QString m_instance;  ///< What was dropped.
    QString m_group;     ///< The step of undo that dropped it.
    QJsonObject m_asked; ///< What the core is asked.
    QJsonArray m_offers;
    int m_current = 0;
    bool m_isLooking = false, m_isWorking = false;
    QString m_labelText;
    double m_labelRatio = 0;
    std::shared_ptr<const render::Image> m_label; ///< The words of the offer beside the pointer's place.
    ApartReader m_reader; ///< Last, so that it ends first.
};
