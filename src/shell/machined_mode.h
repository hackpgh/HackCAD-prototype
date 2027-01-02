/**
 * @file
 * The tool Mark as machined, and the marks of the machined faces in the 3D view (SCR-MACH-04).
 */
#pragma once

#include "apart_reader.h"
#include "render_image.h"
#include "view_layer.h"
#include "workspace_mode.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QSizeF>
#include <QString>
#include <QStringList>

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>

class MachinedPanel;
class QAction;
class SketchPart;
struct MachinedFace;

/**
 * Tints every machined face pale green and puts its finish on it, while View > Show machined faces is on (R-MACH-006 C4). With the
 * tool, a click picks a face, and one on a marked face takes its mark away; OK gives the picked ones the chosen finish in one step.
 */
class MachinedMode : public QObject, public WorkspaceMode, public ViewLayer {
    Q_OBJECT
public:
    /** Builds the panel into the properties and registers the tool; the parts of the host must live longer. */
    explicit MachinedMode(const ModeHost &host);

    MachinedPanel &panel() const { return *m_panel; }
    /** Whether the project has answered with the marks as they are now. */
    bool isSettled() const { return !m_reader.isRunning() && !m_isStale; }
    /** The finishes that the last picture showed on faces. */
    const QStringList &labels() const { return m_labels; }

    std::optional<QString> hint() const override;
    bool hintFades() const override { return m_isOn; }
    std::optional<bool> hasPicked(const QString &what) const override;
    std::optional<ModeStatus> status() const override;
    void useStatus() override;
    std::optional<QString> properties() const override;
    std::optional<QString> name() const override;
    QList<ModeMenuItem> menuItems() const override;

    void draw(render::View &view, const ViewColours &colours) override;
    bool click(const QPointF &at) override;
    bool key(QKeyEvent &event) override;

private:
    /** A face that OK marks. */
    struct Picked {
        QString body;
        std::uint32_t face = 0;
        QString name = {}; ///< Empty until the core has said it.
    };

    void start();
    void end();
    void endTool();
    void commit();
    void read();
    void take(const QJsonObject &answer);
    void show();
    void pick(const QString &body, std::uint32_t face);
    void pickRow(int row);
    void remove(int row);
    void unmark(const QString &id);
    bool isPicked(const QString &body, const QList<std::uint32_t> &faces) const;
    bool isInView() const;
    int lost() const;
    void drawLabel(render::View &view, const MachinedFace &face);
    /** Where the finish of a face stands: a place on it that looks to the eye; nothing when it looks away. */
    std::optional<render::Vec3> placeOn(const render::View &view, const std::string &body, std::uint32_t face) const;

    ModeHost m_host;
    Viewport &m_viewport;
    const SketchPart *m_sketch;
    MachinedPanel *m_panel;
    QAction *m_show;
    QList<MachinedFace> m_marked;
    QList<Picked> m_picked;
    std::optional<int> m_row; ///< Of the list, that the pointer is on.
    QStringList m_labels;
    bool m_isOn = false, m_opened = false, m_isStale = false;
    QHash<QString, std::pair<std::shared_ptr<render::Image>, QSizeF>> m_pictures; ///< By the text.
    double m_ratio = 0;
    ApartReader m_reader; // last: it is deleted first
};
