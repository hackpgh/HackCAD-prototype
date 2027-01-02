/**
 * @file
 * The Edge profile tool: the edges it picks, the sketch of the profile, the ghost and the step it adds (SCR-MODEL-12).
 */
#pragma once

#include "edge_profile_panel.h"
#include "model_operation_mode.h"

#include <QList>
#include <QPointF>
#include <QString>

#include <cstdint>
#include <optional>

/**
 * The tool "edge_profile". Edges selected first are its first picks; while it is on, a click on an edge of a body puts it and the
 * edges that go on from it smoothly into the panel (E2), and a click on a picked one takes that chain out again. The sketch of the
 * profile is chosen in the panel from the sketches of the part (E1). The ghost appears with the first edge and the sketch and grows with
 * each edge (I2); an open profile or a corner too tight for the profile turns it red with the reason, the corner drawn in red (S2, S3).
 * Enter or OK adds one add_edge_profile step; Esc or Cancel leaves the project as it was.
 */
class EdgeProfileMode : public ModelOperationMode {
    Q_OBJECT
public:
    /** Joins the list of the host, and makes the tool work. */
    explicit EdgeProfileMode(const ModeHost &host);
    ~EdgeProfileMode() override;

    EdgeProfilePanel &panel() const { return *m_panel; }
    /** The body whose edges are picked; empty while none is. */
    const QString &body() const { return m_body; }

    bool click(const QPointF &at) override;
    void draw(render::View &view, const ViewColours &colours) override;
    bool hintIsNeeded() const override;
    std::optional<bool> hasOwnPick(const QString &what) const override;
    std::optional<QString> hint() const override;

private:
    void begin() override;
    void forget() override;
    void show() override;
    void readSketches() override;
    bool load(const QJsonObject &step) override;
    bool readFields() override;
    std::optional<Command> command(QString *why) const override;
    QString saying(const QString &name) const override;
    void refuse(const QString &reason) override;
    void pick(const QString &body, std::uint32_t edge);
    std::optional<QList<PickedEdge>> chainOf(const QString &body, std::uint32_t edge);

    EdgeProfilePanel *m_panel;
    QString m_body, m_part;
};
