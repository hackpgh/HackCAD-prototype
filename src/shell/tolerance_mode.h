/**
 * @file
 * The tool Tolerance: how much a size of the model may differ, and the fit of a hole or a shaft (SCR-MACH-02).
 */
#pragma once

#include "apart_reader.h"
#include "view_layer.h"
#include "workspace_mode.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QRectF>
#include <QSizeF>
#include <QString>
#include <QStringList>

#include <memory>
#include <optional>
#include <utility>

namespace render {
struct Image;
}

class QComboBox;
class QFormLayout;
class QWidget;
class TolerancePanel;
class Viewport;
class WrappedLabel;

/**
 * Gives a typed size of a part a tolerance or a fit. The size is the one of the round face that is selected, a label in the view, or a row
 * of the list; the panel shows what its tolerance comes to and the label follows at once. Enter or OK sends one set_tolerance step and the
 * tool stays on for the next size. The sizes of a part are read beside the window.
 */
class ToleranceMode : public QObject, public WorkspaceMode, public ViewLayer {
    Q_OBJECT
public:
    /** Joins the list of the host; it has to come before the sketch, as its Esc wins over that of an open one. */
    explicit ToleranceMode(const ModeHost &host);

    bool isOn() const { return m_on; }
    TolerancePanel &panel() const { return *m_panel; }
    /** Starts the tool with a size: a field of a step, or a dimension of a sketch. */
    void openWith(const QString &feature, const QString &field);
    /** The labels in the view now, as text; for tests. */
    QStringList labels() const;
    /** Where the label of a size was drawn last, empty for none; for tests. */
    QRectF placeOf(const QString &feature, const QString &field) const;

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override { return m_on; }
    std::optional<QString> properties() const override;
    bool wantsEscape() const override { return m_on; }
    void escape() override;
    void projectStarted() override { endTool(); }
    void workspaceLeft() override { endTool(); }
    bool hintFades() const override { return m_on; }
    std::optional<bool> hasPicked(const QString &what) const override;

    void draw(render::View &view, const ViewColours &colours) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool key(QKeyEvent &event) override;

private:
    /** Which size: the step or sketch, and its field or dimension. */
    using Size = std::pair<QString, QString>;

    static Size sizeOf(const QJsonObject &row);
    QJsonObject rowOf(const Size &size) const;
    QString labelOf(const QJsonObject &row) const;
    bool isLabelled(const QJsonObject &row) const;
    void start();
    void end();
    void endTool();
    void readSizes();
    void take(const QJsonObject &answer);
    void showParts();
    void showSizes();
    void follow();
    void open(const Size &size);
    void commit();

    ModeHost m_host;
    Viewport &m_viewport;
    QWidget *m_box; ///< In the properties, which own it.
    QFormLayout *m_choice;
    QComboBox *m_parts, *m_names;
    WrappedLabel *m_message;
    TolerancePanel *m_panel;
    bool m_on = false;
    bool m_opened = false; ///< Whether the properties came over the view for it, in a narrow window.
    QString m_part;
    QJsonArray m_sizes;
    std::optional<Size> m_size, m_wanted; ///< The one that is shown, and the one to show when the sizes are there.
    bool m_follows = false;                ///< Look at the selection when the sizes are there.
    QString m_problem;                     ///< Why there is nothing to show.
    QHash<QString, std::pair<std::shared_ptr<render::Image>, QSizeF>> m_pictures; ///< Of the labels, with their size in the view.
    double m_ratio = 0;                                 ///< What the pictures were made for.
    QList<std::pair<QRectF, Size>> m_places; ///< Where the labels were drawn last.
    ApartReader m_reader;                               ///< Last, as it writes into the others.
};
