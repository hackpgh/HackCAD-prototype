/**
 * @file
 * The Text tool of an open sketch: where a line of text goes, and how it looks while somebody types it (R-SKT-042).
 */
#pragma once

#include "sketch_canvas.h"
#include "sketch_tool.h"
#include "viewport.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QPointF>
#include <QString>
#include <QTimer>

#include <optional>

class Project;

/**
 * SCR-SKETCH-05.I1: a click says where a new text goes, a double-click on a text opens it again; then SketchTextPanel has the words, and
 * this draws them at their place. Until OK nothing in the sketch changes, and all of it is one step of undo.
 */
class SketchText : public SketchToolObject {
    Q_OBJECT
public:
    /** The ID of the tool in the sketch bar. */
    static constexpr QLatin1StringView TEXT{"text"};

    /** Works in a view. Both must live longer. */
    SketchText(Project &project, Viewport &viewport, QObject *parent);

    /** Opens a text of the sketch by its line; nothing happens for a line that is none. */
    void edit(const QString &line);
    /** Whether the words can be typed: for a new text once its place is clicked. */
    bool isOpen() const { return m_open.has_value(); }
    /** The text that is being changed, by its line; empty for a new one and while none is open. */
    QString edited() const { return m_open ? m_open->line : QString(); }
    /** The same as the sketch has it; null for a new one. */
    const SketchState::Text *text() const { return m_sketch ? m_sketch->text(edited()) : nullptr; }
    /** Draws these outlines, of letters whose capital H is 1 high, so high in millimetres; without any a mark blinks where they begin. */
    void show(const QJsonArray &outlines, double height);
    /** Writes the text with the settings of `add_sketch_text` and puts the tool down; the reason when that cannot be done, and it stays open. */
    QString write(QJsonObject args);

    bool has(const QString &tool) const override { return tool == TEXT; }
    QString active() const override { return m_isOn ? QString(TEXT) : QString(); }
    void use(const QString &tool, const SketchSelected &selected) override;
    void switchOff() override { end(); }
    bool escape() override;
    bool enter() override;
    bool hasBegun() const override { return isOpen(); }
    QString hint() const override;
    void setSketch(const std::optional<SketchState> &sketch) override;

    void draw(render::View &view, const ViewColours &colours) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool release(const QMouseEvent &event) override;

signals:
    /** A text was opened: the panel shows it, or starts a new one. */
    void opened();
    /** Its place was clicked, and the words can be typed again. */
    void placed();
    /** Enter in the view, which is the OK of the panel (I2). */
    void acceptWanted();

private:
    /** The text that is open. */
    struct Open {
        QString line;
        render::Vec2 at, way; ///< Its anchor, and which way it runs, with length 1.
        QJsonArray outlines;
        double height = 0;
    };
    void begin(const Open &text);
    void end();

    Project &m_project;
    Viewport &m_viewport;
    std::optional<SketchState> m_sketch;
    std::optional<Open> m_open;
    QTimer m_blink;
    bool m_isOn = false, m_isPressed = false, m_isMarkSeen = true;
};
