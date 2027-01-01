/**
 * @file
 * The interface sketch of a joint: one sketch for a shape on one part and its cut in the other (R-SKT-045, SCR-SKETCH-08).
 */
#pragma once

#include "preview_ghost.h"
#include "view_layer.h"
#include "workspace_mode.h"

#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QString>

class InterfacePanel;
class SketchMode;

/**
 * Has the panel beside the interface sketch of a joint. It opens with the sketch, from the menu of a joint (E1), from the timeline or
 * with a double-click on the sketch, and shows the ghost of the cut, red with the reason when it cannot be made (S2). OK and Finish
 * sketch add the shape and its cut together, or change them (I2); while one of both is not possible neither part changes.
 */
class InterfaceMode : public QObject, public PanelMode, public ViewLayer {
    Q_OBJECT
public:
    /** Joins the list of the host, after StepEdit and SketchPart. */
    explicit InterfaceMode(const ModeHost &host);
    ~InterfaceMode() override;

    InterfacePanel &panel() const;
    const PreviewGhost &ghost() const { return m_ghost; }

    bool isInUse() const override { return !m_drawing.isEmpty(); }
    std::optional<QString> hint() const override;
    void escape() override { cancel(); }
    void projectStarted() override;
    void workspaceLeft() override;
    void draw(render::View &view, const ViewColours &colours) override;

public slots:
    /** Opens the interface sketch of a joint in the plane where its parts meet, a new one when it has none. */
    void open(const QString &mate);

signals:
    /** A joint cannot have an interface sketch, and why. */
    void refused(const QString &why);

private:
    void sketchChanged();
    void projectChanged();
    void show(const QString &drawing, const QJsonObject &joint);
    void request();
    void ghostChanged();
    void accept();
    void apply();
    void cancel();
    void close();
    void goBack();

    ModeHost m_host;
    SketchMode &m_sketch;
    PreviewGhost m_ghost;
    QPointer<InterfacePanel> m_panel;
    QString m_drawing; ///< The interface sketch that the panel is for; empty while it is closed.
    QString m_step;    ///< Its step that adds the shape; empty before there is one.
    QString m_made;    ///< The sketch that open() made, which Cancel takes back.
    QByteArray m_asked; ///< What the ghost was asked for.
    bool m_hasShape = false, m_isEdited = false;
    bool m_isAccepted = false;  ///< To be added as soon as the ghost says that it is possible.
    bool m_isFromAssembly = false, m_openedProperties = false;
    bool m_isApplying = false;
};
