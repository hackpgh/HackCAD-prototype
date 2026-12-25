/**
 * @file
 * The face that the open sketch lies on, tinted (R-SKT-057 C6 and C7, SCR-SKETCH-01.E20).
 */
#pragma once

#include "cut.h"
#include "scene.h"

#include <QObject>
#include <QString>

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class Project;
class Viewport;
struct SketchState;
struct ViewColours;

namespace render {
struct View;
}

/**
 * Fills the face of the model that a sketch lies on with a light tint of the plane colour, with a thin border: every piece that the
 * model in the view has of it, over the body and under the sketch. The core says which faces those are; it is asked when the picture
 * is drawn, and as it does not answer while a part is rebuilt, the last tint stays until it does.
 */
class SketchFaceTint : public QObject {
    Q_OBJECT
public:
    /** The project and the view must live longer. */
    SketchFaceTint(Project &project, Viewport &viewport, QObject *parent);

    /** The sketch whose face is tinted, or none. */
    void setSketch(const std::optional<SketchState> &sketch);
    /** The view shows the model as it was before a step, by its ID; as it is now for an empty one. */
    void setBefore(const QString &step);
    /** Adds it to a picture, under what comes later. */
    void draw(render::View &view, const ViewColours &colours);

private:
    /** A face by its body and its number there. */
    using Face = std::pair<std::string, std::uint32_t>;
    /** What a tint was made of: the bodies of its faces as they were in the view, null for one that was not there, and the cut. */
    struct Made {
        std::vector<const render::Body *> bodies;
        std::optional<render::Cut> cut;
        bool operator==(const Made &) const = default;
    };

    void ask();
    void read();
    void make();

    Project &m_project;
    Viewport &m_viewport;
    QString m_sketch;   ///< Empty when there is none, or when it lies on no face.
    QString m_on;       ///< The face that it lies on, as the project names it.
    QString m_before;
    bool m_asks = false; ///< Whether the core has yet to say which faces they are now.
    std::vector<Face> m_faces;
    std::optional<Made> m_made;
    std::shared_ptr<const render::Body> m_tint; ///< Null when there is none.
};
