/**
 * @file
 * The Hole tool: where it puts holes on a face, their ghost, its panel, and the step it adds (SCR-MODEL-08).
 */
#pragma once

#include "hole_panel.h"
#include "model_operation_mode.h"

#include <QJsonObject>
#include <QPointF>
#include <QString>

#include <optional>

/**
 * The tool "hole" (H, I1). While it is on, a click on a flat face of a body puts a hole there; more clicks on the same face add more
 * holes to the same step, a click on another face starts again on it. The ghost shows the holes as they would be cut, red when one
 * misses the part (S2), amber when it is worth a look (S3, S4), with the words under the fields. Enter or OK adds one add_hole step and
 * selects it; Esc or Cancel leaves the project as it was.
 */
class HoleMode : public ModelOperationMode {
    Q_OBJECT
public:
    /** Joins the list of the host, and makes the tool work. */
    explicit HoleMode(const ModeHost &host);
    ~HoleMode() override;

    HolePanel &panel() const { return *m_panel; }
    /** The face the holes start on, as add_hole names it; empty while none is clicked. */
    const QJsonObject &face() const { return m_face; }

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override;

    void draw(render::View &view, const ViewColours &colours) override;
    bool click(const QPointF &at) override;

private:
    void begin() override;
    void forget() override;
    void show() override;
    void readSketches() override {}
    void refuse(const QString &reason) override;
    QString saying(const QString &name) const override;
    bool readFields() override;
    std::optional<Command> command(QString *why) const override;
    bool load(const QJsonObject &step) override;
    void clear();

    HolePanel *m_panel;
    QJsonObject m_face;
    QString m_part;
};
