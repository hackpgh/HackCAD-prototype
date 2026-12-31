/**
 * @file
 * The wires between parts that no board joins, in the 3D view (R-ELEC-031, SCR-ELEC-06 E4, I2).
 */
#pragma once

#include "apart_reader.h"
#include "view_layer.h"

#include <QColor>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QPointF>
#include <QString>
#include <QTimer>

#include <functional>
#include <memory>
#include <optional>

struct ModeHost;
class Project;
class Settings;
class Viewport;
class WorkspaceSwitch;

namespace render {
class Body;
struct Image;
struct Vec3;
}

/**
 * Reads the wiring list beside the window, after each change, and draws each wire as a thin line in the colour of its net, unless the
 * member hides them. While the tool Wiring works it marks the pins of the parts, and a click on one picks it. The wires are lines of the
 * view and no bodies, so no export and no check meets them (A-REND-1).
 */
class LooseWires : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** Adds itself to the view of the host. */
    explicit LooseWires(const ModeHost &host);
    ~LooseWires() override;

    /** A pin that can be picked. */
    struct Pin {
        QString id, label;
    };
    /** Asks which of several pins is meant, and calls back with it. */
    using Choose = std::function<void(const QList<Pin> &pins, const QPoint &at, const std::function<void(const QString &)> &picked)>;

    /** The view `wiring_list`, as read last. */
    const QJsonObject &list() const { return m_list; }
    /** Whether the answer for the circuit as it is now is still to come. */
    bool isReading() const { return m_later.isActive() || m_reader.isRunning(); }
    /** Marks the pins and lets a click pick them, or not. */
    void setPicking(bool picks);
    /** The pin that a new wire starts from; empty for none. */
    void setFirst(const QString &pin);
    /** Draws the wire of this row of the list over the others; negative for none. */
    void setLit(int row);
    /** How many wires the view shows now. */
    int drawnWires() const;
    /** What asks which pin is meant when several are close together, from now on; for tests. */
    void setChoose(Choose choose) { m_choose = std::move(choose); }

    void draw(render::View &view, const ViewColours &colours) override;
    void hover(const std::optional<QPointF> &at) override;
    bool click(const QPointF &at) override;

signals:
    /** list() is new. */
    void listRead();
    void pinPicked(const QString &pin);

private:
    using Shape = std::shared_ptr<const render::Body>;
    /** The wires of one colour: the view has room for a few layers only. */
    struct Strand {
        QString colour;
        Shape inModel, inAssembly;
    };
    /** A pin near the pointer. */
    struct Near {
        Pin pin;
        QPointF at;
        double distance = 0;
    };

    void read();
    void take(const QJsonObject &list);
    void shapeLit();
    void shapePins();
    QList<Near> pinsNear(const QPointF &at) const;
    void ask(const QList<Near> &pins, const QPointF &at);
    bool isInModel() const;

    Project &m_project;
    Settings &m_settings;
    Viewport &m_viewport;
    WorkspaceSwitch &m_workspaces;
    Choose m_choose;
    QTimer m_later;
    QJsonObject m_list;
    QList<Strand> m_strands;
    Strand m_cables; ///< Without a colour.
    Shape m_pins, m_first, m_litInModel, m_litInAssembly;
    QColor m_litColour;
    QString m_firstPin;
    int m_lit = -1;
    bool m_picks = false;
    std::optional<Near> m_near;
    std::shared_ptr<render::Image> m_label;
    double m_labelRatio = 0;
    ApartReader m_reader; ///< Last, as it delivers to what is above.
};
