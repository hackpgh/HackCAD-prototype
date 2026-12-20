/**
 * @file
 * The Shell and Draft tools: the faces they pick, the ghost, the section, the pull arrow, and the step they add (SCR-MODEL-07).
 */
#pragma once

#include "extrude_arrow.h"
#include "model_operation_mode.h"
#include "shell_panel.h"

#include <QPointF>
#include <QString>

#include <optional>

/**
 * The tools "shell" and "draft", one mode as Fillet and Chamfer are. Shell: a body selected first is hollowed closed, a click on a face
 * of it leaves that face open and another click closes it again (E2); the ghost shows the shell, the panel its section through the
 * middle with the size of each layer (E5, C4), and a wall that does not fit turns it red with the thinnest place outlined (S2). Draft:
 * a click on a face makes it lean, the arrow of the pull direction stands on the body and a click on it turns it round (E8), and a
 * face that cannot lean is outlined in red (S3). Enter or OK adds one add_shell or add_draft step; Esc or Cancel leaves the project
 * as it was, and the 3D view too (I2).
 */
class ShellMode : public ModelOperationMode {
    Q_OBJECT
public:
    /** Joins the list of the host, and makes both tools work. */
    explicit ShellMode(const ModeHost &host);
    ~ShellMode() override;

    ShellPanel &panel() const { return *m_panel; }
    /** The body whose faces are picked; empty while there is none. */
    const QString &body() const { return m_body; }
    /** Where the tip of the pull arrow was drawn last, in pixels of the view; nothing while there is none. */
    std::optional<QPointF> arrowTip() const;

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override;
    void draw(render::View &view, const ViewColours &colours) override;
    bool click(const QPointF &at) override;

private:
    void begin() override;
    void forget() override;
    void show() override;
    void refuse(const QString &reason) override;
    QString saying(const QString &name) const override;
    bool readFields() override;
    std::optional<Command> command(QString *why) const override;
    bool load(const QJsonObject &step) override;
    void useBody(const QString &body);
    void pick(const render::Item &face);
    void placeArrow();

    ShellPanel *m_panel;
    QString m_body, m_part;
    ExtrudeArrow m_arrow;
    std::optional<QPointF> m_tip; ///< Of the arrow as it was drawn last.
};
