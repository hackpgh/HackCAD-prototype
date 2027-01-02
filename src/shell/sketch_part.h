/**
 * @file
 * The sketch as a mode of the workspace: its bar, its rules, its marks and what it says in the hint bar and the properties.
 */
#pragma once

#include "workspace_mode.h"

#include <QObject>
#include <QPointer>

class BodiesButton;
class CornersPanel;
class LibraryRail;
class LostFaceBanner;
class HiddenMarks;
class MarkToggle;
class OverlayPanel;
class PlaneButtons;
class PolygonPanel;
class StyleToggle;
class RuleList;
class SketchBar;
class SketchInPlace;
class SketchMode;
class SketchPatternPanel;
class SketchTextPanel;
class SourceBanner;
class TurningPanel;

/**
 * Puts a SketchMode into the window, SCR-SKETCH-01: the sketch toolbar in place of the toolbar, the banner for a lost face, the
 * toggle of the marks, the list of rules, and the tree and the timeline showing which sketch is open. It deletes what it put
 * into the window when it is deleted.
 */
class SketchPart : public QObject, public WorkspaceMode {
    Q_OBJECT
public:
    /** Builds the mode and joins the list of the host. */
    explicit SketchPart(const ModeHost &host);
    ~SketchPart() override;

    /** The sketch mode, which lives as long as this. */
    SketchMode &mode() const { return *m_mode; }
    /** The selected sketches in the view; null when the view has gone. */
    SketchInPlace *inPlace() const;
    /** Puts the panel of a mode that works beside the open sketch above the shapes and the rules, in the properties. */
    void insertPanel(QBoxLayout &properties, QWidget &panel);

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override;
    /** What a drawing tool of the sketch says stays; only the hint of the Sketch tool, which asks for a plane, fades. */
    bool hintFades() const override;
    std::optional<bool> hasPicked(const QString &what) const override;
    std::optional<ModeStatus> status() const override;
    void useStatus() override;
    std::optional<QString> name() const override;
    std::optional<QString> properties() const override;
    QWidget *bar() const override;
    bool isOpen() const override;
    bool wantsEscape() const override;
    void escape() override;
    QList<SearchEntry> searchEntries() const override;
    bool useEntry(const QString &id) override;
    void projectStarted() override;
    void workspaceLeft() override;

private:
    void refresh();
    void showSource();
    void showBodies();
    /** Lets the shapes of library parts into the open sketch, from the library beside it (R-LIB-019). */
    void joinLibrary();

    SketchMode *m_mode;
    QPointer<SketchBar> m_bar;
    QPointer<LostFaceBanner> m_lostFace;
    QPointer<SourceBanner> m_source;
    QPointer<PlaneButtons> m_planes; ///< The origin planes while a new sketch waits for one, SCR-SKETCH-01.E15.
    QPointer<HiddenMarks> m_hidden;
    QPointer<MarkToggle> m_marks;
    QPointer<StyleToggle> m_style;
    QPointer<BodiesButton> m_bodies;
    QPointer<SketchInPlace> m_inPlace; ///< The selected sketches in the view, R-SKT-047.
    QPointer<RuleList> m_rules;
    QPointer<CornersPanel> m_corners;
    QPointer<PolygonPanel> m_polygon;
    QPointer<SketchPatternPanel> m_pattern; ///< SCR-SKETCH-02.E8
    QPointer<SketchTextPanel> m_text; ///< SCR-SKETCH-05
    QPointer<TurningPanel> m_turning; ///< SCR-WOOD-06
    QPointer<OverlayPanel> m_overlays; ///< SCR-SKETCH-02.E9
    QPointer<LibraryRail> m_library;
    Project &m_project;
    ToolRegister &m_tools;
    ModelTree &m_tree;
    Timeline &m_timeline;
    Viewport &m_viewport;
    Settings &m_settings;
};
