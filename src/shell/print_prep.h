/**
 * @file
 * The work of the Print tab around the filaments: its bar, Orient, Supports, the quantity and Pack ▸ Auto with the plates (R-TYPE-010,
 * R-PRT-006 to R-PRT-009, SCR-PRINT-01.E4, E5, S1, S3, S4, I4, I5, SCR-PRINT-02).
 */
#pragma once

#include "latest_job.h"
#include "workspace_mode.h"

#include <QByteArray>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QWidget>

#include <functional>
#include <memory>
#include <optional>

class OrientPanel;
class PlateStrip;
class PrintSupports;
class Project;
class QLabel;
class QPushButton;
class QSpinBox;
class QToolButton;
class Selection;
class Viewport;
class WorkspaceSwitch;
struct hc_apart;

/** Whether the project has a Print tab: it is based on 3D printing, or one of its bodies has the process print (R-TYPE-010 C3). */
bool hasPrintTab(const Project &project);

/**
 * On the Print tab its bar takes the place of the toolbar: Orient (with a printed body selected) opens the cards of SCR-PRINT-02,
 * Supports shows where the bodies need them, Pack ▸ Auto packs the plates beside the window and keeps them as one step of undo, Export
 * 3MF comes with #52. Without a printer, Supports and Pack are grey and say why. Without a printed body the view says "Nothing to print
 * yet" with a button to Model (S1). The plates lie under the view (PlateStrip), dimmed when the model changed since (S4). The properties
 * have the supports' line and the quantity of the selected body.
 */
class PrintPrep : public QObject, public WorkspaceMode {
    Q_OBJECT
public:
    explicit PrintPrep(const ModeHost &host);
    ~PrintPrep() override;

    QWidget *bar() const override { return m_bar; }
    bool isOpen() const override;
    bool wantsEscape() const override;
    void escape() override;
    void projectStarted() override;
    void workspaceLeft() override;

    /** Goes to the Print tab with this body selected and opens Orient for it. */
    void orient(const QString &body);
    /** Pack ▸ Auto: packs beside the window, then keeps the plates. */
    void pack();
    bool isPacking() const { return m_job.isRunning(); }

    OrientPanel &orientPanel() const;
    PrintSupports &supports() const { return *m_supports; }
    PlateStrip &plates() const;
    QWidget &emptyState() const { return *m_empty; }
    QSpinBox &quantity() const { return *m_quantity; }
    QToolButton &orientButton() const { return *m_orientButton; }
    QToolButton &supportsButton() const { return *m_supportsButton; }
    QToolButton &packButton() const { return *m_packButton; }
    QToolButton &exportButton() const { return *m_exportButton; }
    /** What the panel says about the supports, the quantity or the packing, as shown. */
    QString supportsText() const;

private:
    struct Asked {
        std::shared_ptr<hc_apart> apart;
    };
    void refresh();
    void showPanel();
    void showPlates();
    void packed(const std::optional<QByteArray> &text);
    void setQuantity(int quantity);
    /** The printed body that is selected, or empty. */
    QString selectedBody() const;
    bool isShown() const;

    Project &m_project;
    Selection &m_selection;
    Viewport &m_viewport;
    WorkspaceSwitch &m_workspaces;
    std::function<void()> m_showModel;
    bool m_tab = false, m_printer = false;
    QStringList m_printed; ///< The IDs of the printed bodies.
    QPointer<QWidget> m_bar, m_empty, m_panel; ///< Belong to the window once it has put them in place.
    QToolButton *m_orientButton, *m_supportsButton, *m_packButton, *m_exportButton;
    QLabel *m_supportsLine, *m_treeLine, *m_said, *m_placed;
    QSpinBox *m_quantity;
    int m_shownQuantity = 1;
    QPointer<OrientPanel> m_orient;
    PrintSupports *m_supports;
    QPointer<PlateStrip> m_plates;
    QTimer m_later{this}; ///< Asks the core once for a row of changes.
    LatestJob<Asked, std::optional<QByteArray>> m_job; ///< Last, so that its thread ends before the rest goes.
};
