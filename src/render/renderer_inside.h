/**
 * @file
 * What the renderer keeps on the graphics device (A-REND-1). Private to renderer.cpp and renderer_pen.cpp, the only code that
 * gets WebGPU.
 */
#pragma once

#include "render_support.h"
#include "renderer.h"

#include <webgpu/webgpu_cpp.h>

#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace render {

/** What others tell the renderer, from any thread; Dawn may do so after the renderer is gone. */
struct Mail {
    std::atomic<bool> lost = false;
    std::mutex guard;
    std::function<void()> tell;
    std::vector<std::string> mistakes;
};

struct Renderer::Inside {
    /** The buffers of one body on the device. */
    struct Uploaded {
        std::shared_ptr<const Body> body;
        wgpu::Buffer vertices, triangles, segments;
        bool used = true;
    };
    /** A picture over the model on the device. */
    struct Pasted {
        std::shared_ptr<const Image> image;
        wgpu::BindGroup group;
        bool used = true;
    };
    /** What is drawn into before it becomes the picture. */
    struct Canvas {
        std::uint32_t width = 0, height = 0;
        wgpu::TextureView colour, depth;
    };

    bool none_found;
    Window window;
    Problem problem;
    std::optional<Device> device_info;
    std::shared_ptr<Mail> mail = std::make_shared<Mail>();
    std::function<void()> tell;
    int starts = 0;
    Frame frame; // the last one

    wgpu::Instance instance;
    wgpu::Device device;
    wgpu::Queue queue;
    wgpu::Surface surface;
    wgpu::TextureFormat format = wgpu::TextureFormat::RGBA8Unorm;
    bool can_copy = false; // from the window's surface
    std::uint32_t surface_width = 0, surface_height = 0;
    Canvas canvas;

    wgpu::Buffer view_buffer, paint_buffer, stand_buffer, extra_buffer, flat_buffer;
    wgpu::BindGroup paints;
    wgpu::BindGroupLayout paint_layout, image_layout;
    std::size_t paint_room = LOOKS + 16 * BODY_PAINTS; ///< How many Paints the buffer has room for.
    std::size_t stand_room = 16;                       ///< The same for the Stands.
    std::map<std::string, std::size_t, std::less<>> own_paints; ///< The first of the BodyPaints of each of View::colours.
    std::map<std::string, std::size_t, std::less<>> stands; ///< Which Stand a body has; none when it is where its mesh has it.
    wgpu::RenderPipeline surfaces, glass, through, lines, over, flats;
    wgpu::RenderPipeline depths; ///< Draws no colour, only how near a surface is.
    std::map<const Body *, Uploaded> bodies;
    std::map<const Image *, Pasted> images;
    std::shared_ptr<const Image> white = std::make_shared<Image>(Image{1, 1, {255, 255, 255, 255}});

    bool fail(std::string reason, std::string details) {
        problem = {std::move(reason), std::move(details)};
        return false;
    }

    /** Lets go of the device and all that is on it. */
    void stop() {
        {
            const std::lock_guard lock(mail->guard);
            mail->tell = nullptr; // what goes now was not lost
        }
        if (surface && device)
            surface.Unconfigure();
        bodies.clear();
        images.clear();
        surfaces = glass = through = depths = lines = over = flats = nullptr;
        paints = nullptr;
        paint_layout = image_layout = nullptr;
        view_buffer = paint_buffer = stand_buffer = extra_buffer = flat_buffer = nullptr;
        canvas = {};
        surface_width = surface_height = 0;
        surface = nullptr;
        queue = nullptr;
        device = nullptr;
        device_info.reset();
    }

    bool start();
    wgpu::Device request_device(const wgpu::Adapter &adapter, std::string &said);
    bool choose_format(const wgpu::Adapter &adapter, const std::string &name, const std::string &driver);
    void make_buffers();
    void make_surface();
    void make_pipelines();
    wgpu::Buffer buffer(wgpu::BufferUsage usage, const void *data, std::size_t size);
    void refill(wgpu::Buffer &buffer, wgpu::BufferUsage usage, const void *data, std::size_t size);
    bool ready() { return device && !mail->lost; }
    Uploaded &upload(const std::shared_ptr<const Body> &body);
    const wgpu::BindGroup &paste(const std::shared_ptr<const Image> &image);
    bool configure(const Size &size);
    struct Pen;
    void draw(const wgpu::TextureView &target, std::uint32_t width, std::uint32_t height, const Scene &scene, const View &view);
    void resize_canvas(std::uint32_t width, std::uint32_t height);
    void write_tables(const Scene &scene, const View &view);
    void record_pass(const wgpu::TextureView &target, const Scene &scene, const View &view, const std::vector<Marked> &marked,
                     const Dots &dots, std::size_t flats);
    std::optional<Image> read(const wgpu::Texture &texture, std::uint32_t width, std::uint32_t height);
};

/** The drawing commands of one picture. */
struct Renderer::Inside::Pen {
    Inside &in;
    const wgpu::RenderPassEncoder &pass;
    const Scene &scene;
    const View &view;
    const std::vector<Marked> &marked;

    /** Draws from now on with a Paint, and with a Stand: 0 for what is where its mesh has it. */
    void use(std::size_t which, std::size_t stand = 0) const {
        const std::array offsets{static_cast<std::uint32_t>(which * sizeof(PaintData)), static_cast<std::uint32_t>(stand * sizeof(StandData))};
        pass.SetBindGroup(0, in.paints, offsets.size(), offsets.data());
    }
    /** The Stand of a body. */
    std::size_t stand(const std::string &body) const {
        const auto found = in.stands.find(body);
        return found == in.stands.end() ? 0 : found->second;
    }
    void triangles(const Uploaded &mine, const Range &range) const {
        if (range.count == 0)
            return;
        pass.SetVertexBuffer(0, mine.vertices);
        pass.SetIndexBuffer(mine.triangles, wgpu::IndexFormat::Uint32);
        pass.DrawIndexed(range.count, 1, range.first);
    }
    void segments(const Uploaded &mine, const Range &range) const {
        if (range.count == 0)
            return;
        pass.SetVertexBuffer(0, mine.segments);
        pass.Draw(6, range.count, 0, range.first);
    }
    static Range all_triangles(const Body &b) { return Range{0, static_cast<std::uint32_t>(b.triangles.size())}; }
    static Range all_segments(const Body &b) { return Range{0, static_cast<std::uint32_t>(b.segments.size())}; }

    /** Which Paints a body has instead of those of the style, or 0; and whether what is behind it shows through it. */
    struct Look {
        std::size_t paints = 0;
        bool clear = false;
    };
    Look look(const std::string &body) const;
    void mark_faces(const std::string &id, std::size_t hovered, std::size_t selected) const;
    void mark_edges(const std::string &id, std::size_t hovered, std::size_t selected) const;

    void cut_faces(const std::string &id, std::size_t paint) const;
    /** In the Paint and the Stand in use, which are those of the body. */
    void cut_edges(const std::string &id) const;

    void faces() const;
    void edges() const;
    /** The Paint of one of View::face_colours. */
    std::size_t face_paint(std::size_t number) const { return LOOKS + BODY_PAINTS * view.colours.size() + number; }
    /** The faces of a body that have a colour of their own: the number of it by where the triangles of the face begin. */
    using Coloured = std::map<std::uint32_t, std::size_t>;
    /** One body that shows what is behind it. */
    struct Clear {
        const std::string &id;
        const Placed &body;
        std::size_t paints;
        double depth; ///< Of the middle of its box.
        const Coloured *coloured;
    };
    void clear_depths(std::span<const Clear> bodies) const;
    void own_faces(const Clear &clear) const;
    void clear_faces(std::span<const Clear> bodies) const;
    void clear_edges(std::span<const Clear> bodies) const;
    void clear_bodies() const;
    void layers() const;
    void labels(std::size_t from, std::size_t to) const;
    void dots(const Dots &found) const;
    void flats(std::size_t count) const;
};

} // namespace render
