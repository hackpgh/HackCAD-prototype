/**
 * @file
 * What the 3D view adds while the model is seen from straight below (R-VIEW-004).
 */
#pragma once

#include "ghosts.h"
#include "latest_job.h"
#include "renderer.h"
#include "scene.h"
#include "theme.h"
#include "view_layer.h"

#include <QFont>
#include <QObject>
#include <QRectF>
#include <QSizeF>
#include <QString>

#include <array>
#include <map>
#include <memory>
#include <optional>
#include <string>

class QLabel;
class QWidget;
class Viewport;

/**
 * The label "Bottom (flipped on X)" and the marks FRONT and BACK, SCR-SHELL-06.E4 and E5, and the ghosts of what is on the top of the
 * model. All of it is there while the camera looks straight up at the model with the front at the top of the screen, whatever brought it
 * there, and goes with the first picture from elsewhere: draw() asks the camera each time, so no way into or out of the view is missed.
 *
 * Everything is part of the picture, so clicks go to what is below it and nothing in it can be selected or snapped to. The ghosts are
 * found on a thread of their own, through a LatestJob. They are drawn only with the very bodies that they were found in: after a rebuild
 * there are none until the new ones are ready.
 */
class BottomView : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** Adds itself to the view, below every other layer, and goes with it. */
    explicit BottomView(Viewport &view);
    /** Stops looking for ghosts, and waits until the thread has ended. */
    ~BottomView() override;

    void draw(render::View &view, const ViewColours &colours) override;

    /** Whether a camera sees the model as after a flip about X: from below along its up direction, the front at the top, within 1 degree. */
    static bool isFlipped(const render::Camera &camera);

    /** The ghosts that the view shows; null before they are found, and in every other view. */
    const render::Ghosts *ghosts() const { return m_shows && isCurrent() ? m_ghosts.get() : nullptr; }

private:
    using Bodies = std::map<std::string, std::shared_ptr<const render::Body>>;
    /** A text as a picture for the renderer. */
    struct Text {
        std::shared_ptr<const render::Image> image;
        QSizeF size; ///< In units of the view.
    };
    enum Words { OneLine, TwoLines, Front, Back, COUNT };
    /** What the texts look like; they are painted again when it changes. */
    struct Look {
        QFont font;
        QColor text, ground, accent;
        double pixels = 0, scale = 0;
        bool operator==(const Look &) const = default;
    };
    /** Where the texts are, in units of the view. */
    struct Places {
        std::optional<QRectF> label, front, back;
        bool twoLines = false;
        bool operator==(const Places &) const = default;
    };
    /** What the thread works on: the bodies, how long the dashes are, and the ghosts when only the dashes are to be cut again. */
    struct Wanted {
        render::Scene scene;
        double unit = 0;
        std::shared_ptr<const render::Ghosts> ghosts;
    };
    /** What it finds. */
    struct Found {
        std::shared_ptr<const render::Ghosts> ghosts;
        std::shared_ptr<const render::Body> outlines, pockets;
    };

    bool isCurrent() const;
    void drawGhosts(render::View &view, const ViewColours &colours);
    void find(double unit);
    static Found look(const Wanted &wanted, const JobToken &token);
    void found(const Wanted &wanted, Found result);
    Text paint(Words words) const;
    void paintTexts(const ViewColours &colours);
    Places arrange(const render::View &view) const;
    void follow();

    Viewport &m_view;
    QLabel *m_label = nullptr, *m_front = nullptr, *m_back = nullptr; ///< For screen readers; they paint nothing.
    QWidget *m_marks = nullptr;

    bool m_shows = false, m_follows = false;
    Look m_look;
    std::array<Text, COUNT> m_texts;
    Places m_places;

    Bodies m_bodies; ///< In which the ghosts were found.
    std::shared_ptr<const render::Ghosts> m_ghosts;
    std::shared_ptr<const render::Body> m_outlines, m_pockets;
    double m_unit = 0; ///< How many mm a unit of the view was when they were cut into dashes.
    LatestJob<Wanted, Found> m_job; ///< Last, so that its thread has ended before the rest goes.
};
