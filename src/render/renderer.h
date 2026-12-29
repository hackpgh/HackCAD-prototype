/**
 * @file
 * Draws a scene, into a window or into a picture, on the graphics device of the computer (A-REND-1).
 *
 * Only renderer.cpp knows WebGPU and Dawn. All functions are to be called from one thread.
 */
#pragma once

#include "camera.h"
#include "scene.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace render {

/** What draws on behalf of Dawn. */
enum class System { metal, direct3d12, vulkan, other };

/** The graphics device in use. */
struct Device {
    System system = System::other;
    std::string name;      ///< As the driver gives it, such as "Apple M4".
    std::string driver;    ///< What the driver says about itself; may be empty.
    bool software = false; ///< The processor draws, because the computer has no graphics device.
};

/** A part of the screen that belongs to the shell. */
struct Window {
    /** What the handles are. */
    enum class Sort {
        none,        ///< There is no window; only pictures are drawn.
        metal_layer, ///< `handle` is a CAMetalLayer.
        win32,       ///< `handle` is an HWND and `display` the HINSTANCE.
        xlib,        ///< `handle` is an X window and `display` the Display.
    };
    Sort sort = Sort::none;
    void *display = nullptr;
    std::uintptr_t handle = 0;
};

/** A colour with parts from 0 to 1. */
struct Colour {
    float red = 0, green = 0, blue = 0, alpha = 1;
};

/** The colours of a view. */
struct Style {
    Colour background, face, edge;
    Colour hover_face, hover_edge;       ///< What the pointer is on.
    Colour selected_face, selected_edge; ///< What is selected.
    Colour plane, plane_edge;            ///< The origin planes; the fill is transparent.
};

/** A picture: 8 bits each of red, green, blue and alpha per pixel, row by row from the top. */
struct Image {
    std::uint32_t width = 0, height = 0;
    std::vector<std::uint8_t> pixels;
};

/** Label::under of what is over all layers and areas. */
inline constexpr std::size_t ON_TOP = std::numeric_limits<std::size_t>::max();

/** A picture over the model, with its upper left corner at a pixel. Its colours are already multiplied by its alpha. */
struct Label {
    Vec2 at;
    std::shared_ptr<const Image> image; ///< Kept on the device for as long as the same one is drawn.
    std::size_t under = ON_TOP;         ///< The number of the first layer that is drawn over it; it is over the model as well.
};

/** An area of one colour over the model. */
struct Area {
    Rectangle place;
    Colour colour;
};

/** Surfaces and lines that help with the work on a model and are no part of it, such as the grid of a sketch. */
struct Layer {
    std::shared_ptr<const Body> body; ///< Kept on the device for as long as the same one is drawn.
    Colour fill, line;                ///< A fill that is fully transparent is left out.
    double width = 1;                 ///< Of the lines, in units of the desktop.
    bool over = false;                ///< The lines can be seen through the model.
    bool through = false;             ///< So can the fill, as of what is to be cut out of a body.
};

/** How many layers a view can have; more are left out. */
inline constexpr std::size_t LAYERS = 32;

/** How the bodies are drawn (R-VIEW-007 C1). Layers, labels and the origin planes look the same in all of them. */
enum class Display : std::uint8_t {
    shaded,       ///< Faces without edges, but for the marked ones.
    shaded_edges, ///< Faces with the edges that they do not hide.
    wireframe,    ///< All edges and no faces; a body without any edge, such as a ball, is drawn as in x-ray, or nobody would see it.
    xray,         ///< See-through faces with all edges.
};

/** How opaque the faces are in x-ray (R-VIEW-007 C2), and those of what is in front of the selection (R-VIEW-008 C1). */
inline constexpr float XRAY_ALPHA = 0.3F, IN_FRONT_ALPHA = 0.12F;

/** A face that has a colour of its own over that of its body, such as the filament of its slot (R-PRT-004 C1). */
struct FaceColour {
    std::string body;
    std::uint32_t face = 0; ///< As Scene::Body::faces counts them.
    Colour colour;          ///< Opaque; on a see-through body it is drawn as see-through as that.
};

/** How a scene is shown. */
struct View {
    Camera camera;
    Size size;        ///< In pixels of the screen.
    double scale = 1; ///< Pixels per unit of the desktop: 2 makes lines twice as many pixels wide.
    Style style;
    std::map<std::string, Colour> colours; ///< Of single bodies by their ID, instead of that of the style; see-through with an alpha below 1.
    std::vector<FaceColour> face_colours;  ///< Over those of their bodies.
    Display display = Display::shaded_edges;
    std::set<std::string> in_front; ///< The bodies drawn faint and with dashed edges, by their ID; in the two shaded displays only.
    std::optional<Item> hovered;
    std::vector<Item> selected;
    bool origin_planes = false;
    double plane_half = 50;    ///< From the middle of each origin plane to its sides, in mm (origin_plane_half()).
    std::vector<Layer> layers; ///< Later ones over earlier ones.
    std::vector<Area> areas;
    std::vector<Label> labels; ///< Over the areas, or among the layers.
    bool moving = false;       ///< The camera is moving: when the model has too many triangles, lighter meshes (detail.h).
};

/** What the last picture showed of the model. */
struct Frame {
    std::size_t triangles = 0;        ///< Of the bodies, each counted once.
    std::size_t lighter = 0;          ///< How many bodies were drawn with a lighter mesh.
    std::vector<std::string> bodies; ///< The IDs of the bodies drawn.
};

/** Why nothing can be drawn. */
struct Problem {
    std::string reason;  ///< For members.
    std::string details; ///< For a problem report, as the graphics system gives it.
};

/** The box around the three origin planes, which are 100 mm wide. */
inline constexpr Bounds ORIGIN_PLANES{{-50, -50, -50}, {50, 50, 50}};

/**
 * Half the side of the origin planes that reach around bodies with these bounds: 10 % of their largest extent beyond them on every
 * side, and never less than the 100 mm planes of an empty project (R-SKT-051 C5).
 */
double origin_plane_half(const std::optional<Bounds> &bodies);

/** Draws scenes on one graphics device. When that is lost, the next drawing starts it again. */
class Renderer {
public:
    /** A renderer that draws nothing until start(). `none_found` makes it fail as on a computer without a device. */
    explicit Renderer(bool none_found = false);
    ~Renderer();
    Renderer(const Renderer &) = delete;
    Renderer &operator=(const Renderer &) = delete;

    /** Looks for a device that can draw into a window. False when there is none; then problem() says why. */
    bool start(const Window &window);
    /** Why the last function that gave false or nothing did so. */
    const Problem &problem() const;
    /** The device in use; null before start(). */
    const Device *device() const;

    /** Draws into the window. With `copy`, also gives what was drawn there. */
    bool draw(const Scene &scene, const View &view, Image *copy = nullptr);
    /** Draws into a picture instead. */
    std::optional<Image> picture(const Scene &scene, const View &view);

    /** Calls a function when the device is lost; it may come from any thread. */
    void on_lost(std::function<void()> tell);
    /** Loses the device, for tests. */
    void lose_device();
    /** How often a device was started. */
    int starts() const;
    /** What the last picture showed of the model, for tests and measurements. */
    const Frame &last_frame() const;
    /** The mistakes that WebGPU has reported, for tests: there should be none. */
    std::vector<std::string> mistakes() const;

private:
    struct Inside;
    std::unique_ptr<Inside> in_;
};

} // namespace render
