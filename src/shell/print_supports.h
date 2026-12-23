/**
 * @file
 * Where a body needs supports as it lies, hatched in red on the model (R-PRT-007 C1 to C6, SCR-PRINT-01.S3).
 */
#pragma once

#include "latest_job.h"
#include "view_layer.h"

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QStringList>

#include "scene.h"

#include <memory>
#include <optional>
#include <vector>

class Project;
class Viewport;
struct hc_apart;

/**
 * Supports, on the Print tab: the core finds the faces that hang over more than the printer's limit, with each body lying as it was
 * oriented or as it would be (the view `print_supports`, beside the window); this draws them red and hatched on the model and says in one
 * line how many areas need supports, with the suggestion of tree supports where they suit.
 */
class PrintSupports : public QObject, public ViewLayer {
    Q_OBJECT
public:
    PrintSupports(Project &project, Viewport &viewport, QObject *parent);
    ~PrintSupports() override;

    /** Looks at these bodies, or at all printed ones for an empty list, and shows the result when it comes. */
    void look(const QStringList &bodies);
    /** Shows nothing any more. */
    void stop();
    bool isOn() const { return m_on; }
    /** What is said about the supports: "Supports needed: 2 areas", "Supports: none needed", or empty while looking. */
    const QString &line() const { return m_line; }
    /** The suggestion of tree supports, or empty. */
    const QString &treeLine() const { return m_tree; }

    void draw(render::View &view, const ViewColours &colours) override;

signals:
    /** line() or what is drawn changed. */
    void changed();

private:
    struct Asked {
        QStringList bodies;
        std::shared_ptr<hc_apart> apart;
    };
    void found(const std::optional<QByteArray> &text);

    Project &m_project;
    Viewport &m_viewport;
    bool m_on = false;
    QStringList m_bodies;
    QString m_line, m_tree;
    std::vector<std::shared_ptr<const render::Body>> m_surfaces;
    LatestJob<Asked, std::optional<QByteArray>> m_job; ///< Last, so that its thread ends before the rest goes.
};
