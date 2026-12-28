/**
 * @file
 * Lumber and sheet goods in the workspace: using them, and the board that lies at the origin (SCR-WOOD-01, R-WOOD-002).
 */
#pragma once

#include "stock_facts.h"
#include "vec.h"
#include "view_layer.h"
#include "workspace_mode.h"

#include <QObject>
#include <QPointer>
#include <QString>

#include <functional>
#include <memory>
#include <optional>

class LibraryRail;
class ModelTree;
class Project;
class ProjectTypes;
class Selection;
class StockList;
class StockPanel;
class ToolRegister;
class Viewport;
class WorkspaceSwitch;

namespace render {
class Body;
struct Image;
}

/**
 * Joins the cards of the library, the panel of a stock in the properties, the list of the project's stock over the view and the
 * project. A card that is used gives its stock to the selected parts, else to those drawn next; in an empty model, or dragged into the
 * view, the board also lies at the origin (R-WOOD-002 C6, C7). It is drawn here: it is no part and no body.
 */
class StockMode : public QObject, public WorkspaceMode, public ViewLayer {
    Q_OBJECT
public:
    /** Builds the panel and the list, takes the drops of the view, and joins the list of the host. */
    explicit StockMode(const ModeHost &host);
    ~StockMode() override;

    /** Use this stock: for the selected parts, or for those drawn next (SCR-WOOD-01 E2, I1). */
    void use(const QString &id) { apply(id, false); }
    /** Set as project stock (E3). */
    void setProjectStock(const QString &id);
    /** Shows a stock in the properties. `opens`: also where a narrow window has them closed. */
    void showStock(const QString &id, bool opens = true);
    /**
     * Lays this stock at the origin while a part is cut from it, without changing the project, instead of the board that lies there; empty
     * ends that. A stock whose sizes are not all known is not drawn.
     */
    void layForCut(const QString &id);
    /** The length, width and thickness of the board at the origin; nothing when there is none. */
    std::optional<render::Vec3> laidSize() const;

    std::optional<QString> hint() const override;
    /** None, so that no other name is there: the panel has its own. */
    std::optional<QString> name() const override;
    std::optional<QString> properties() const override;
    bool wantsEscape() const override { return isShowing(); }
    void escape() override { closePanel(); }
    void projectStarted() override { closePanel(); }
    void workspaceLeft() override { closePanel(); }

    void draw(render::View &view, const ViewColours &colours) override;

signals:
    /** A part of a metal is to be made, (SCR-MACH-01.I1): a metal does not lie at the origin. */
    void barWanted(const QString &stock);
    /** Another stock is shown in the properties, or none. */
    void shownChanged();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void apply(const QString &id, bool lay);
    bool isMetal(const QString &id) const;
    void execute(const QString &id, QJsonObject args);
    QStringList chosenParts() const;
    bool isCutting() const;
    const ProjectStock *laidStock() const;
    bool isShowing() const;
    bool canPlace() const;
    void closePanel();
    void refresh();
    void showList();
    void lay();

    Project &m_project;
    Selection &m_selection;
    ToolRegister &m_tools;
    Viewport &m_viewport;
    ModelTree &m_tree;
    LibraryRail &m_library;
    WorkspaceSwitch &m_workspaces;
    const ProjectTypes &m_types;
    std::function<bool(bool)> m_openProperties;
    QPointer<StockPanel> m_panel;
    QPointer<StockList> m_list;
    ProjectStocks m_stocks;
    QString m_cut; ///< The stock that a part is cut from now.
    bool m_opened = false; ///< Whether the properties were opened over a narrow window for it.
    std::shared_ptr<const render::Body> m_board, m_edges;
    std::shared_ptr<render::Image> m_lengthLabel, m_widthLabel; ///< For the pixels of the view they were made for.
    double m_ratio = 0;
};
