/**
 * @file
 * Pulls the placed parts apart on the Assembly tab, and finds those that share volume (R-ASM-008, R-ASM-009, SCR-ASM-02).
 */
#pragma once

#include "apart_reader.h"
#include "fit_places.h"
#include "interference_check.h"
#include "view_layer.h"
#include "viewport.h"
#include "workspace_mode.h"

#include <QObject>
#include <QString>

#include <functional>
#include <optional>

class AssemblyWork;
class ExplodedView;
class ExplodePanel;

/**
 * While its panel is open the slider and Space take the assembly apart, in the reverse of the order in which it goes together. Only what
 * is drawn moves: the exploded view of the test fit does it (ExplodedView). The check runs beside the window, and what it found is marked
 * in the view while the parts are together. Parts can be chosen meanwhile, but not moved.
 */
class ExplodeMode : public QObject, public WorkspaceMode, public ViewLayer {
    Q_OBJECT
public:
    /** Builds its panel into the host; `work` must live longer. */
    ExplodeMode(const ModeHost &host, AssemblyWork &work, QObject *parent);
    ~ExplodeMode() override;

    ExplodePanel &panel() const { return *m_panel; }
    ExplodedView &exploded() const { return *m_exploded; }
    InterferenceCheck &check() const { return *m_check; }

    bool isInUse() const { return m_isOpen; }
    void open();
    /** Opens it with the keyboard on the check. */
    void openCheck();
    /** Puts the parts together and closes the panel; the view goes back to where it was. */
    void close();
    /** Whether the order shown is that of the assembly as it is. */
    bool isCurrent() const { return m_isCurrent; }

    std::optional<QString> name() const override;
    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override { return m_isOpen; }
    void escape() override { close(); }
    bool wantsEscape() const override { return m_isOpen; }
    std::optional<QString> properties() const override;

    void draw(render::View &view, const ViewColours &colours) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool key(QKeyEvent &event) override;

signals:
    /** The panel is about to open: what else shows parts elsewhere has to end first. */
    void opening();
    /** The panel opened or closed. */
    void openChanged();

private:
    void changed();
    void readOrder();
    void takeOrder(const QJsonObject &answer);
    void showCheck();
    void showMoved();
    void showPlace(const FitPlace &place);
    void moveRow(int from, int to);
    void standAsChecked(bool stands);
    int bodiesToCheck() const;

    Project &m_project;
    AssemblyWork &m_work;
    Viewport &m_view;
    ExplodePanel *m_panel;
    ExplodedView *m_exploded;
    InterferenceCheck *m_check;
    FitMarks m_marks;
    std::function<bool(bool)> m_openProperties;
    std::optional<Viewport::Place> m_before; ///< Where the view was.
    QString m_group;           ///< The sub-assembly whose parts have steps of their own, by its path.
    bool m_isOpen = false, m_isCurrent = false;
    bool m_opened = false;     ///< It opened the properties over a narrow window.
    bool m_standsElse = false; ///< Parts are shown at the ends of their joints, where the check had them.
    ApartReader m_reader;      ///< Last, so that it ends first.
};
