/**
 * @file
 * Pattern, Mirror and Combine, and making a mirrored motor mount an idler end: what they pick in the 3D view, the ghost, the panel,
 * and the step each adds (SCR-MODEL-11).
 */
#pragma once

#include "model_operation_mode.h"
#include "pattern_panel.h"

#include <QJsonObject>
#include <QList>
#include <QPointF>
#include <QString>
#include <QStringList>

#include <optional>

class QAction;

/**
 * The tools "pattern" (P), "mirror" and "combine", one mode (I1), and the item "Make this an idler end…" of the Insert menu (E11).
 * A body that is selected when a tool starts is what it works on; a click on a body picks it instead. Of Combine the first body is the
 * one that is kept, and a click on another body adds it to the others or takes it away again. A mirror across a face takes the flat
 * face that is clicked once the body is picked. The ghost shows the step as it would be made, amber when copies miss the part or
 * bodies stay apart (S3, S4), red with the reason when it cannot be made. Enter or OK adds one add_pattern, add_mirror, add_combine or
 * add_idler_end step and selects it; Esc or Cancel leaves the project as it was.
 */
class PatternMode : public ModelOperationMode {
    Q_OBJECT
public:
    /** Joins the list of the host, and makes the three tools work. */
    explicit PatternMode(const ModeHost &host);
    ~PatternMode() override;

    PatternPanel &panel() const { return *m_panel; }
    /** The body that is repeated, mirrored, kept by Combine or made an idler end; empty while none is picked. */
    const QString &body() const { return m_body; }
    /** The other bodies of Combine. */
    const QStringList &others() const { return m_others; }
    /** "Make this an idler end…" (E11): enabled on the body of a mirror of a motor mount, grey with the reason otherwise (S5). */
    QAction &idlerItem() const { return *m_idler; }

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override;
    std::optional<bool> hasOwnPick(const QString &what) const override;
    QList<ModeMenuItem> menuItems() const override;

    void draw(render::View &view, const ViewColours &colours) override;
    bool click(const QPointF &at) override;

private:
    void begin() override;
    void added(const QString &step) override;
    void forget() override;
    void show() override;
    bool load(const QJsonObject &step) override;
    void refuse(const QString &reason) override;
    QString saying(const QString &name) const override;
    bool readFields() override;
    std::optional<Command> command(QString *why) const override;
    void pickBody(const QString &body);
    void clear();
    void offerIdler();
    QString nameOf(const QString &body) const;
    QString missing() const;

    PatternPanel *m_panel;
    QAction *m_idler;
    QString m_body, m_part, m_idlerFor;
    QStringList m_others;
    QJsonObject m_face;
};
