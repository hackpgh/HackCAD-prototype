#include "renderer.h"

#include "shaders.h"

#include <webgpu/webgpu_cpp.h>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <dawn/native/DawnNative.h>
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <cstring>
#include <limits>
#include <map>
#include <mutex>
#include <span>
#include <string_view>
#include <utility>

namespace render {
namespace {

constexpr std::uint64_t PATIENCE = 30'000'000'000; // nanoseconds; a slow software device needs some of them to start
constexpr wgpu::TextureFormat DEPTH = wgpu::TextureFormat::Depth32Float;
constexpr std::uint32_t SAMPLES = 4; // per pixel, for smooth edges

/** The View of the shaders. */
struct ViewData {
    std::array<float, 16> matrix;
    float size[4], right[4], up[4], back[4], eye[4], pixel[4];
};

/** The Paint of the shaders; a device wants each at a multiple of 256 bytes. */
struct alignas(256) PaintData {
    float colour[4], shape[4];
};

/** Which Paint is for what. */
enum Paint : std::uint32_t {
    FACE, HOVER_FACE, SELECTED_FACE, EDGE, HOVER_EDGE, SELECTED_EDGE, HOVER_DOT, SELECTED_DOT, PLANE, PLANE_EDGE, PAINTS
};

/** One rectangle over the model. */
struct FlatData {
    float place[4], colour[4];
};

/** What others tell the renderer, from any thread; Dawn may do so after the renderer is gone. */
struct Mail {
    std::atomic<bool> lost = false;
    std::mutex guard;
    std::function<void()> tell;
    std::vector<std::string> mistakes;
};

std::string text(wgpu::StringView view) { return std::string(std::string_view(view)); }

void put(float (&to)[4], const Vec3 &v, double w = 0) {
    to[0] = static_cast<float>(v.x);
    to[1] = static_cast<float>(v.y);
    to[2] = static_cast<float>(v.z);
    to[3] = static_cast<float>(w);
}

wgpu::BackendType wanted_backend() {
#if defined(__APPLE__)
    return wgpu::BackendType::Metal;
#elif defined(_WIN32)
    return wgpu::BackendType::D3D12;
#else
    return wgpu::BackendType::Vulkan;
#endif
}

#ifdef _WIN32
/** The folder of Windows' own libraries, with a backslash at the end; empty when Windows does not say. */
std::string system_folder() {
    std::array<char, MAX_PATH + 1> place{};
    const UINT length = GetSystemDirectoryA(place.data(), static_cast<UINT>(place.size()));
    if (length == 0 || length >= place.size())
        return {};
    std::string folder(place.data(), length);
    if (folder.back() != '\\')
        folder += '\\';
    return folder;
}
#endif

const char *wanted_name() {
    switch (wanted_backend()) {
    case wgpu::BackendType::Metal:
        return "Metal";
    case wgpu::BackendType::D3D12:
        return "Direct3D 12";
    default:
        return "Vulkan";
    }
}

} // namespace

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

    wgpu::Instance instance;
    wgpu::Device device;
    wgpu::Queue queue;
    wgpu::Surface surface;
    wgpu::TextureFormat format = wgpu::TextureFormat::RGBA8Unorm;
    bool can_copy = false; // from the window's surface
    std::uint32_t surface_width = 0, surface_height = 0;
    Canvas canvas;

    wgpu::Buffer view_buffer, paint_buffer, extra_buffer, flat_buffer;
    wgpu::BindGroup paints;
    wgpu::BindGroupLayout image_layout;
    wgpu::RenderPipeline surfaces, glass, lines, flats;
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
        surfaces = glass = lines = flats = nullptr;
        paints = nullptr;
        image_layout = nullptr;
        view_buffer = paint_buffer = extra_buffer = flat_buffer = nullptr;
        canvas = {};
        surface_width = surface_height = 0;
        surface = nullptr;
        queue = nullptr;
        device = nullptr;
        device_info.reset();
    }

    bool start();
    void make_surface();
    void make_pipelines();
    wgpu::Buffer buffer(wgpu::BufferUsage usage, const void *data, std::size_t size);
    void refill(wgpu::Buffer &buffer, wgpu::BufferUsage usage, const void *data, std::size_t size);
    bool ready() { return device && !mail->lost; }
    Uploaded &upload(const std::shared_ptr<const Body> &body);
    const wgpu::BindGroup &paste(const std::shared_ptr<const Image> &image);
    bool configure(const Size &size);
    void draw(const wgpu::TextureView &target, std::uint32_t width, std::uint32_t height, const Scene &scene, const View &view);
    std::optional<Image> read(const wgpu::Texture &texture, std::uint32_t width, std::uint32_t height);
};

bool Renderer::Inside::start() {
    stop();
    ++starts;
    const std::string no_device = std::string("No graphics device that can use ") + wanted_name() + " was found.";
    if (none_found)
        return fail(no_device, "None was looked for, as a test asked.");
    if (!instance) {
        static constexpr wgpu::InstanceFeatureName WAITING = wgpu::InstanceFeatureName::TimedWaitAny;
        wgpu::InstanceDescriptor settings;
        settings.requiredFeatureCount = 1;
        settings.requiredFeatures = &WAITING;
#ifdef _WIN32
        // Dawn looks for d3dcompiler_47.dll beside itself and the program, then by its bare name in a way that Windows refuses
        // (error 87). So it has to be told where Windows keeps it. Dawn copies the path before CreateInstance returns.
        const std::string folder = system_folder();
        std::array<std::string_view, 1> folders{folder};
        dawn::native::DawnInstanceDescriptor places;
        places.additionalRuntimeSearchPaths = folders;
        if (!folder.empty())
            settings.nextInChain = &places;
#endif
        instance = wgpu::CreateInstance(&settings);
        if (!instance)
            return fail("The graphics system could not be started.", "wgpu::CreateInstance gave nothing.");
    }
    make_surface();

    wgpu::Adapter adapter;
    std::string said;
    wgpu::RequestAdapterOptions options;
    options.powerPreference = wgpu::PowerPreference::HighPerformance;
    options.backendType = wanted_backend();
    options.compatibleSurface = surface;
    // On Windows, Dawn translates shaders with dxcompiler.dll and dxil.dll and gives no device without them. The compiler that
    // is part of Windows, d3dcompiler_47.dll, is enough for ours, so neither has to be shipped (docs/dependencies.md).
    static constexpr const char *SHIPPED_COMPILER = "use_dxc";
    wgpu::DawnTogglesDescriptor toggles;
    toggles.disabledToggleCount = 1;
    toggles.disabledToggles = &SHIPPED_COMPILER;
    if (wanted_backend() == wgpu::BackendType::D3D12)
        options.nextInChain = &toggles;
    for (const bool software : {false, true}) {
        if (adapter)
            break;
        options.forceFallbackAdapter = software; // the processor draws, for want of anything better
        instance.WaitAny(instance.RequestAdapter(&options, wgpu::CallbackMode::WaitAnyOnly,
                                                 [&](wgpu::RequestAdapterStatus, wgpu::Adapter found, wgpu::StringView message) {
                                                     adapter = std::move(found);
                                                     said += (said.empty() ? "" : " ") + text(message);
                                                 }),
                         PATIENCE);
    }
    if (!adapter)
        return fail(no_device, said);

    wgpu::AdapterInfo info;
    adapter.GetInfo(&info);
    const std::string name = text(info.device), driver = text(info.description);

    mail = std::make_shared<Mail>();
    mail->tell = tell;
    wgpu::DeviceDescriptor settings;
    settings.SetDeviceLostCallback(wgpu::CallbackMode::AllowSpontaneous,
                                   [to = mail](const wgpu::Device &, wgpu::DeviceLostReason reason, wgpu::StringView) {
                                       if (reason == wgpu::DeviceLostReason::CallbackCancelled)
                                           return;
                                       const std::lock_guard lock(to->guard);
                                       if (!to->lost.exchange(true) && to->tell)
                                           to->tell();
                                   });
    // WebGPU passes a plain pointer here, so the mail has to live as long as the device can speak: for good.
    static std::vector<std::shared_ptr<Mail>> kept;
    kept.push_back(mail);
    settings.SetUncapturedErrorCallback(
        [](const wgpu::Device &, wgpu::ErrorType, wgpu::StringView message, Mail *to) {
            const std::lock_guard lock(to->guard);
            to->mistakes.push_back(text(message));
        },
        mail.get());
    wgpu::Device made;
    said.clear();
    instance.WaitAny(adapter.RequestDevice(&settings, wgpu::CallbackMode::WaitAnyOnly,
                                           [&](wgpu::RequestDeviceStatus, wgpu::Device found, wgpu::StringView message) {
                                               made = std::move(found);
                                               said = text(message);
                                           }),
                     PATIENCE);
    if (!made)
        return fail("The graphics device \"" + name + "\" could not be started.", driver + ": " + said);
    device = std::move(made);
    queue = device.GetQueue();

    device_info = Device{info.backendType == wgpu::BackendType::Metal    ? System::metal
                         : info.backendType == wgpu::BackendType::D3D12  ? System::direct3d12
                         : info.backendType == wgpu::BackendType::Vulkan ? System::vulkan
                                                                         : System::other,
                         name, info.adapterType == wgpu::AdapterType::CPU};

    format = wgpu::TextureFormat::RGBA8Unorm;
    can_copy = false;
    if (surface) {
        wgpu::SurfaceCapabilities can;
        surface.GetCapabilities(adapter, &can);
        const std::span formats(can.formats, can.formatCount);
        for (const auto plain : {wgpu::TextureFormat::RGBA8Unorm, wgpu::TextureFormat::BGRA8Unorm}) {
            if (std::find(formats.begin(), formats.end(), plain) != formats.end())
                format = plain;
        }
        if (std::find(formats.begin(), formats.end(), format) == formats.end())
            return fail("The graphics device \"" + name + "\" cannot draw into the window.", driver + ": no 8-bit format");
        can_copy = (can.usages & wgpu::TextureUsage::CopySrc) != wgpu::TextureUsage::None;
    }
    make_pipelines();
    return true;
}

/** Makes the surface that stands for the window. */
void Renderer::Inside::make_surface() {
    wgpu::SurfaceDescriptor settings;
    wgpu::SurfaceSourceMetalLayer metal;
    wgpu::SurfaceSourceWindowsHWND win32;
    wgpu::SurfaceSourceXlibWindow xlib;
    switch (window.sort) {
    case Window::Sort::none:
        return;
    case Window::Sort::metal_layer:
        metal.layer = reinterpret_cast<void *>(window.handle);
        settings.nextInChain = &metal;
        break;
    case Window::Sort::win32:
        win32.hwnd = reinterpret_cast<void *>(window.handle);
        win32.hinstance = window.display;
        settings.nextInChain = &win32;
        break;
    case Window::Sort::xlib:
        xlib.display = window.display;
        xlib.window = window.handle;
        settings.nextInChain = &xlib;
        break;
    }
    surface = instance.CreateSurface(&settings);
}

void Renderer::Inside::make_pipelines() {
    wgpu::ShaderSourceWGSL source;
    source.code = SHADERS;
    wgpu::ShaderModuleDescriptor module_settings;
    module_settings.nextInChain = &source;
    const wgpu::ShaderModule shaders = device.CreateShaderModule(&module_settings);

    std::array<wgpu::BindGroupLayoutEntry, 2> entries;
    for (std::uint32_t i = 0; i < 2; ++i) {
        entries[i].binding = i;
        entries[i].visibility = wgpu::ShaderStage::Vertex | wgpu::ShaderStage::Fragment;
        entries[i].buffer.type = wgpu::BufferBindingType::Uniform;
        entries[i].buffer.hasDynamicOffset = i == 1;
    }
    wgpu::BindGroupLayoutDescriptor layout_settings;
    layout_settings.entryCount = entries.size();
    layout_settings.entries = entries.data();
    const wgpu::BindGroupLayout paint_layout = device.CreateBindGroupLayout(&layout_settings);

    wgpu::BindGroupLayoutEntry image_entry;
    image_entry.visibility = wgpu::ShaderStage::Vertex | wgpu::ShaderStage::Fragment;
    image_entry.texture.sampleType = wgpu::TextureSampleType::Float;
    image_entry.texture.viewDimension = wgpu::TextureViewDimension::e2D;
    layout_settings.entryCount = 1;
    layout_settings.entries = &image_entry;
    image_layout = device.CreateBindGroupLayout(&layout_settings);

    const std::array<wgpu::BindGroupLayout, 2> layouts{paint_layout, image_layout};
    wgpu::PipelineLayoutDescriptor all_settings;
    all_settings.bindGroupLayoutCount = 1;
    all_settings.bindGroupLayouts = layouts.data();
    const wgpu::PipelineLayout plain = device.CreatePipelineLayout(&all_settings);
    all_settings.bindGroupLayoutCount = 2;
    const wgpu::PipelineLayout with_image = device.CreatePipelineLayout(&all_settings);

    wgpu::BlendState blend; // colours come multiplied by their alpha
    blend.color = {wgpu::BlendOperation::Add, wgpu::BlendFactor::One, wgpu::BlendFactor::OneMinusSrcAlpha};
    blend.alpha = blend.color;
    wgpu::ColorTargetState target;
    target.format = format;
    target.blend = &blend;

    const auto make = [&](const char *points, const char *colour, const wgpu::PipelineLayout &layout, bool per_instance,
                          std::span<const wgpu::VertexAttribute> attributes, std::uint64_t stride, bool writes_depth, int push_back) {
        wgpu::VertexBufferLayout buffer_layout;
        buffer_layout.stepMode = per_instance ? wgpu::VertexStepMode::Instance : wgpu::VertexStepMode::Vertex;
        buffer_layout.arrayStride = stride;
        buffer_layout.attributeCount = attributes.size();
        buffer_layout.attributes = attributes.data();
        wgpu::FragmentState fragment;
        fragment.module = shaders;
        fragment.entryPoint = colour;
        fragment.targetCount = 1;
        fragment.targets = &target;
        wgpu::DepthStencilState depth;
        depth.format = DEPTH;
        depth.depthWriteEnabled = writes_depth ? wgpu::OptionalBool::True : wgpu::OptionalBool::False;
        depth.depthCompare = wgpu::CompareFunction::GreaterEqual; // 1 is near, 0 far
        depth.depthBias = -push_back;
        depth.depthBiasSlopeScale = static_cast<float>(-push_back);
        wgpu::RenderPipelineDescriptor settings;
        settings.layout = layout;
        settings.vertex.module = shaders;
        settings.vertex.entryPoint = points;
        settings.vertex.bufferCount = 1;
        settings.vertex.buffers = &buffer_layout;
        settings.primitive.topology = wgpu::PrimitiveTopology::TriangleList;
        settings.multisample.count = SAMPLES;
        settings.depthStencil = &depth;
        settings.fragment = &fragment;
        return device.CreateRenderPipeline(&settings);
    };
    const auto attribute = [](wgpu::VertexFormat what, std::uint64_t offset, std::uint32_t location) {
        wgpu::VertexAttribute result;
        result.format = what;
        result.offset = offset;
        result.shaderLocation = location;
        return result;
    };
    const std::array two_points{attribute(wgpu::VertexFormat::Float32x3, 0, 0), attribute(wgpu::VertexFormat::Float32x3, 12, 1)};
    const std::array two_fours{attribute(wgpu::VertexFormat::Float32x4, 0, 0), attribute(wgpu::VertexFormat::Float32x4, 16, 1)};
    surfaces = make("surface_points", "surface_colour", plain, false, two_points, sizeof(Body::Vertex), true, 1);
    glass = make("surface_points", "surface_colour", plain, false, two_points, sizeof(Body::Vertex), false, 1);
    lines = make("line_points", "line_colour", plain, true, two_points, sizeof(Body::Segment), false, 0);
    flats = make("flat_points", "flat_colour", with_image, true, two_fours, sizeof(FlatData), false, 0);

    const auto room = [&](std::uint64_t size) {
        wgpu::BufferDescriptor settings;
        settings.usage = wgpu::BufferUsage::Uniform | wgpu::BufferUsage::CopyDst;
        settings.size = size;
        return device.CreateBuffer(&settings);
    };
    view_buffer = room(sizeof(ViewData));
    paint_buffer = room(sizeof(PaintData) * PAINTS);
    std::array<wgpu::BindGroupEntry, 2> bound;
    bound[0].binding = 0;
    bound[0].buffer = view_buffer;
    bound[0].size = sizeof(ViewData);
    bound[1].binding = 1;
    bound[1].buffer = paint_buffer;
    bound[1].size = sizeof(PaintData);
    wgpu::BindGroupDescriptor group;
    group.layout = paint_layout;
    group.entryCount = bound.size();
    group.entries = bound.data();
    paints = device.CreateBindGroup(&group);
}

wgpu::Buffer Renderer::Inside::buffer(wgpu::BufferUsage usage, const void *data, std::size_t size) {
    if (size == 0)
        return nullptr;
    wgpu::BufferDescriptor settings;
    settings.usage = usage | wgpu::BufferUsage::CopyDst;
    settings.size = size; // all data here is a multiple of 4 bytes, as WebGPU wants
    wgpu::Buffer made = device.CreateBuffer(&settings);
    queue.WriteBuffer(made, 0, data, size);
    return made;
}

/** Puts data that changes with every picture into a buffer, which grows when it has to. */
void Renderer::Inside::refill(wgpu::Buffer &old, wgpu::BufferUsage usage, const void *data, std::size_t size) {
    if (!old || old.GetSize() < size)
        old = buffer(usage, data, size);
    else if (size > 0)
        queue.WriteBuffer(old, 0, data, size);
}

Renderer::Inside::Uploaded &Renderer::Inside::upload(const std::shared_ptr<const Body> &body) {
    auto &mine = bodies[body.get()];
    mine.used = true;
    if (mine.body)
        return mine;
    const auto bytes = [](const auto &list) { return list.size() * sizeof(list[0]); };
    mine.body = body;
    mine.vertices = buffer(wgpu::BufferUsage::Vertex, body->vertices.data(), bytes(body->vertices));
    mine.triangles = buffer(wgpu::BufferUsage::Index, body->triangles.data(), bytes(body->triangles));
    mine.segments = buffer(wgpu::BufferUsage::Vertex, body->segments.data(), bytes(body->segments));
    return mine;
}

const wgpu::BindGroup &Renderer::Inside::paste(const std::shared_ptr<const Image> &image) {
    auto &mine = images[image.get()];
    mine.used = true;
    if (mine.image)
        return mine.group;
    mine.image = image;
    wgpu::TextureDescriptor settings;
    settings.usage = wgpu::TextureUsage::TextureBinding | wgpu::TextureUsage::CopyDst;
    settings.size = {image->width, image->height};
    settings.format = wgpu::TextureFormat::RGBA8Unorm;
    const wgpu::Texture texture = device.CreateTexture(&settings);
    wgpu::TexelCopyTextureInfo to;
    to.texture = texture;
    wgpu::TexelCopyBufferLayout layout;
    layout.bytesPerRow = image->width * 4;
    layout.rowsPerImage = image->height;
    queue.WriteTexture(&to, image->pixels.data(), image->pixels.size(), &layout, &settings.size);
    wgpu::BindGroupEntry entry;
    entry.textureView = texture.CreateView();
    wgpu::BindGroupDescriptor group;
    group.layout = image_layout;
    group.entryCount = 1;
    group.entries = &entry;
    mine.group = device.CreateBindGroup(&group);
    return mine.group;
}

/** Fits the window's surface to a size. */
bool Renderer::Inside::configure(const Size &size) {
    const auto width = static_cast<std::uint32_t>(size.width), height = static_cast<std::uint32_t>(size.height);
    if (surface_width == width && surface_height == height)
        return true;
    wgpu::SurfaceConfiguration settings;
    settings.device = device;
    settings.format = format;
    settings.usage = wgpu::TextureUsage::RenderAttachment;
    if (can_copy)
        settings.usage |= wgpu::TextureUsage::CopySrc;
    settings.width = width;
    settings.height = height;
    settings.presentMode = wgpu::PresentMode::Fifo;
    surface.Configure(&settings);
    surface_width = width;
    surface_height = height;
    return true;
}

namespace {

/** The near and the far depth that take in all of some boxes. */
std::pair<double, double> depths(const Camera &camera, const std::vector<Bounds> &boxes) {
    double closest = std::numeric_limits<double>::infinity(), farthest = -closest;
    for (const Bounds &box : boxes) {
        for (int corner = 0; corner < 8; ++corner) {
            const Vec3 p{corner & 1 ? box.high.x : box.low.x, corner & 2 ? box.high.y : box.low.y,
                         corner & 4 ? box.high.z : box.low.z};
            const double depth = camera.project(p, {}).depth;
            closest = std::min(closest, depth);
            farthest = std::max(farthest, depth);
        }
    }
    if (!(closest <= farthest))
        return {1, 2};
    const double room = std::max({(farthest - closest) * 0.01, camera.height * 0.01, 1e-3});
    closest -= room;
    farthest += room;
    if (camera.perspective) {
        farthest = std::max(farthest, camera.height * 1e-3);
        closest = std::max(closest, farthest * 1e-5); // in front of the eye
    }
    return {closest, farthest};
}

/** The three origin planes: front (XZ), right (YZ) and top (XY). */
const Body &origin_planes() {
    static const std::unique_ptr<const Body> planes = [] {
        constexpr float R = 50;
        static_assert(R == ORIGIN_PLANES.high.x);
        std::vector<float> positions, normals, lines;
        std::vector<std::uint32_t> triangles, faces, starts{0}, edges;
        const auto add = [](std::vector<float> &to, const float (&p)[3]) { to.insert(to.end(), p, p + 3); };
        for (int axis = 0; axis < 3; ++axis) {
            float corners[4][3]{};
            constexpr float SIDES[4][2] = {{-R, -R}, {R, -R}, {R, R}, {-R, R}};
            float normal[3]{};
            normal[axis] = 1;
            for (int i = 0; i < 4; ++i) {
                corners[i][(axis + 1) % 3] = SIDES[i][0];
                corners[i][(axis + 2) % 3] = SIDES[i][1];
            }
            const auto first = static_cast<std::uint32_t>(positions.size() / 3);
            for (int i = 0; i < 5; ++i) {
                if (i < 4) {
                    add(positions, corners[i]);
                    add(normals, normal);
                }
                add(lines, corners[i % 4]);
            }
            for (const std::uint32_t i : {0, 1, 2, 0, 2, 3})
                triangles.push_back(first + i);
            faces.insert(faces.end(), 2, static_cast<std::uint32_t>(axis + 1));
            starts.push_back(static_cast<std::uint32_t>(lines.size() / 3));
            edges.push_back(static_cast<std::uint32_t>(axis + 1));
        }
        return std::make_unique<const Body>(hc_mesh{positions.size() / 3, positions.data(), normals.data(), faces.size(),
                                                    triangles.data(), faces.data(), edges.size(), starts.data(), edges.data(),
                                                    lines.data()});
    }();
    return *planes;
}

} // namespace

void Renderer::Inside::draw(const wgpu::TextureView &target, std::uint32_t width, std::uint32_t height, const Scene &scene,
                            const View &view) {
    if (canvas.width != width || canvas.height != height) {
        wgpu::TextureDescriptor settings;
        settings.usage = wgpu::TextureUsage::RenderAttachment;
        settings.size = {width, height};
        settings.sampleCount = SAMPLES;
        settings.format = format;
        canvas.colour = device.CreateTexture(&settings).CreateView();
        settings.format = DEPTH;
        canvas.depth = device.CreateTexture(&settings).CreateView();
        canvas.width = width;
        canvas.height = height;
    }

    std::vector<Bounds> boxes;
    for (const auto &[id, body] : scene.bodies())
        boxes.push_back(body->bounds);
    if (view.origin_planes)
        boxes.push_back(ORIGIN_PLANES);
    const auto [closest, farthest] = depths(view.camera, boxes);
    const Camera &camera = view.camera;
    ViewData data{};
    data.matrix = camera.matrix(view.size, closest, farthest);
    put(data.size, {view.size.width, view.size.height, 0});
    put(data.right, camera.right());
    put(data.up, camera.up());
    put(data.back, camera.back());
    put(data.eye, camera.perspective ? camera.eye() : Vec3{}, camera.perspective ? 1 : 0);
    put(data.pixel, {(camera.perspective ? 2 * HALF_VIEW : camera.height) / view.size.height, 0, 0});
    queue.WriteBuffer(view_buffer, 0, &data, sizeof data);

    std::array<PaintData, PAINTS> paint{};
    const auto mix = [&](Paint which, const Colour &c, double line_width, double towards_eye, bool lit) {
        paint[which] = {{c.red, c.green, c.blue, c.alpha},
                        {static_cast<float>(line_width * view.scale), static_cast<float>(towards_eye * view.scale), lit ? 1.0F : 0.0F, 0}};
    };
    const Style &style = view.style;
    mix(FACE, style.face, 0, 0, true);
    mix(HOVER_FACE, style.hover_face, 0, 0, true);
    mix(SELECTED_FACE, style.selected_face, 0, 0, true);
    mix(EDGE, style.edge, 1.3, 1, false);
    mix(HOVER_EDGE, style.hover_edge, 2, 1.5, false);
    mix(SELECTED_EDGE, style.selected_edge, 3.5, 1.5, false);
    mix(HOVER_DOT, style.hover_edge, 7, 3, false);
    mix(SELECTED_DOT, style.selected_edge, 9, 3, false);
    mix(PLANE, style.plane, 0, 0, false);
    mix(PLANE_EDGE, style.plane_edge, 1.3, 0, false);
    queue.WriteBuffer(paint_buffer, 0, paint.data(), sizeof paint);

    // The origin planes and the dots at marked corners, all from one buffer.
    std::vector<Body::Segment> extra;
    struct Marked {
        const Item *item;
        bool selected;
    };
    std::vector<Marked> marked;
    for (const Item &item : view.selected)
        marked.push_back({&item, true});
    if (view.hovered && std::find(view.selected.begin(), view.selected.end(), *view.hovered) == view.selected.end())
        marked.push_back({&*view.hovered, false});
    std::erase_if(marked, [&](const Marked &m) { return !scene.has(*m.item); });
    std::stable_sort(marked.begin(), marked.end(), [](const Marked &a, const Marked &b) { return a.selected < b.selected; });
    std::uint32_t hovered_dots = 0, selected_dots = 0;
    for (const auto &[item, selected] : marked) {
        if (item->kind != Kind::vertex)
            continue;
        const Vec3 &p = scene.find(item->body)->corners[item->number - 1];
        const float x = static_cast<float>(p.x), y = static_cast<float>(p.y), z = static_cast<float>(p.z);
        extra.push_back({{x, y, z}, {x, y, z}});
        ++(selected ? selected_dots : hovered_dots);
    }
    refill(extra_buffer, wgpu::BufferUsage::Vertex, extra.data(), extra.size() * sizeof(Body::Segment));

    std::vector<FlatData> flat;
    const auto add_flat = [&](const Rectangle &r, const Colour &c) {
        flat.push_back({{static_cast<float>(r.from.x), static_cast<float>(r.from.y), static_cast<float>(r.to.x), static_cast<float>(r.to.y)},
                        {c.red * c.alpha, c.green * c.alpha, c.blue * c.alpha, c.alpha}});
    };
    for (const Area &area : view.areas)
        add_flat(area.place, area.colour);
    for (const Label &label : view.labels) {
        const Vec2 from{std::round(label.at.x), std::round(label.at.y)}; // on whole pixels, or letters would blur
        add_flat({from, from + Vec2{static_cast<double>(label.image->width), static_cast<double>(label.image->height)}}, {1, 1, 1, 1});
    }
    refill(flat_buffer, wgpu::BufferUsage::Vertex, flat.data(), flat.size() * sizeof(FlatData));

    for (auto &[key, mine] : bodies)
        mine.used = false;
    for (auto &[key, mine] : images)
        mine.used = false;
    static const std::shared_ptr<const Body> planes(&origin_planes(), [](const Body *) {});

    wgpu::RenderPassColorAttachment colour;
    colour.view = canvas.colour;
    colour.resolveTarget = target;
    colour.loadOp = wgpu::LoadOp::Clear;
    colour.storeOp = wgpu::StoreOp::Discard;
    colour.clearValue = {style.background.red, style.background.green, style.background.blue, 1};
    wgpu::RenderPassDepthStencilAttachment depth;
    depth.view = canvas.depth;
    depth.depthLoadOp = wgpu::LoadOp::Clear;
    depth.depthStoreOp = wgpu::StoreOp::Discard;
    depth.depthClearValue = 0;
    wgpu::RenderPassDescriptor settings;
    settings.colorAttachmentCount = 1;
    settings.colorAttachments = &colour;
    settings.depthStencilAttachment = &depth;
    const wgpu::CommandEncoder encoder = device.CreateCommandEncoder();
    const wgpu::RenderPassEncoder pass = encoder.BeginRenderPass(&settings);

    const auto use = [&](Paint which) {
        const auto offset = static_cast<std::uint32_t>(which * sizeof(PaintData));
        pass.SetBindGroup(0, paints, 1, &offset);
    };
    const auto draw_triangles = [&](const Uploaded &mine, const Range &range) {
        if (range.count == 0)
            return;
        pass.SetVertexBuffer(0, mine.vertices);
        pass.SetIndexBuffer(mine.triangles, wgpu::IndexFormat::Uint32);
        pass.DrawIndexed(range.count, 1, range.first);
    };
    const auto draw_lines = [&](const Uploaded &mine, const Range &range) {
        if (range.count == 0)
            return;
        pass.SetVertexBuffer(0, mine.segments);
        pass.Draw(6, range.count, 0, range.first);
    };
    const auto all_triangles = [](const Body &b) { return Range{0, static_cast<std::uint32_t>(b.triangles.size())}; };
    const auto all_segments = [](const Body &b) { return Range{0, static_cast<std::uint32_t>(b.segments.size())}; };

    pass.SetPipeline(surfaces);
    use(FACE);
    for (const auto &[id, body] : scene.bodies())
        draw_triangles(upload(body), all_triangles(*body));
    for (const auto &[item, selected] : marked) {
        const auto &body = scene.bodies().at(item->body);
        use(selected ? SELECTED_FACE : HOVER_FACE);
        if (item->kind == Kind::face)
            draw_triangles(upload(body), body->faces[item->number]);
        else if (item->kind == Kind::body)
            draw_triangles(upload(body), all_triangles(*body));
    }

    pass.SetPipeline(lines);
    use(EDGE);
    for (const auto &[id, body] : scene.bodies())
        draw_lines(upload(body), all_segments(*body));
    if (view.origin_planes) {
        use(PLANE_EDGE);
        draw_lines(upload(planes), all_segments(*planes));
        pass.SetPipeline(glass);
        use(PLANE);
        draw_triangles(upload(planes), all_triangles(*planes));
        pass.SetPipeline(lines);
    }
    for (const auto &[item, selected] : marked) {
        const auto &body = scene.bodies().at(item->body);
        use(selected ? SELECTED_EDGE : HOVER_EDGE);
        if (item->kind == Kind::edge)
            draw_lines(upload(body), body->edges[item->number]);
        else if (item->kind == Kind::body)
            draw_lines(upload(body), all_segments(*body));
        else if (item->kind == Kind::face)
            for (const std::uint32_t edge : body->face_edges[item->number])
                draw_lines(upload(body), body->edges[edge]);
    }
    if (!extra.empty()) {
        pass.SetVertexBuffer(0, extra_buffer);
        use(HOVER_DOT);
        pass.Draw(6, hovered_dots, 0, 0);
        use(SELECTED_DOT);
        pass.Draw(6, selected_dots, 0, hovered_dots);
    }

    if (!flat.empty()) {
        pass.SetPipeline(flats);
        use(FACE);
        pass.SetVertexBuffer(0, flat_buffer);
        pass.SetBindGroup(1, paste(white));
        const auto areas = static_cast<std::uint32_t>(view.areas.size());
        pass.Draw(6, areas);
        for (std::uint32_t i = 0; i < view.labels.size(); ++i) {
            pass.SetBindGroup(1, paste(view.labels[i].image));
            pass.Draw(6, 1, 0, areas + i);
        }
    }
    pass.End();
    const wgpu::CommandBuffer commands = encoder.Finish();
    queue.Submit(1, &commands);

    std::erase_if(bodies, [](const auto &entry) { return !entry.second.used; });
    std::erase_if(images, [](const auto &entry) { return !entry.second.used; });
}

/** Fetches a texture from the device. */
std::optional<Image> Renderer::Inside::read(const wgpu::Texture &texture, std::uint32_t width, std::uint32_t height) {
    const std::uint32_t row = (width * 4 + 255) / 256 * 256; // WebGPU wants multiples of 256
    wgpu::BufferDescriptor settings;
    settings.usage = wgpu::BufferUsage::CopyDst | wgpu::BufferUsage::MapRead;
    settings.size = std::uint64_t{row} * height;
    const wgpu::Buffer buffer = device.CreateBuffer(&settings);
    wgpu::TexelCopyTextureInfo from;
    from.texture = texture;
    wgpu::TexelCopyBufferInfo to;
    to.buffer = buffer;
    to.layout.bytesPerRow = row;
    to.layout.rowsPerImage = height;
    const wgpu::Extent3D size{width, height};
    const wgpu::CommandEncoder encoder = device.CreateCommandEncoder();
    encoder.CopyTextureToBuffer(&from, &to, &size);
    const wgpu::CommandBuffer commands = encoder.Finish();
    queue.Submit(1, &commands);

    bool mapped = false;
    std::string said;
    instance.WaitAny(buffer.MapAsync(wgpu::MapMode::Read, 0, settings.size, wgpu::CallbackMode::WaitAnyOnly,
                                     [&](wgpu::MapAsyncStatus status, wgpu::StringView message) {
                                         mapped = status == wgpu::MapAsyncStatus::Success;
                                         said = text(message);
                                     }),
                     PATIENCE);
    if (!mapped) {
        fail("The picture could not be fetched from the graphics device.", said);
        return std::nullopt;
    }
    Image image{width, height, std::vector<std::uint8_t>(std::size_t{width} * height * 4)};
    const auto *bytes = static_cast<const std::uint8_t *>(buffer.GetConstMappedRange(0, settings.size));
    for (std::uint32_t y = 0; y < height; ++y)
        std::memcpy(image.pixels.data() + std::size_t{y} * width * 4, bytes + std::size_t{y} * row, std::size_t{width} * 4);
    buffer.Unmap();
    if (format == wgpu::TextureFormat::BGRA8Unorm) {
        for (std::size_t i = 0; i < image.pixels.size(); i += 4)
            std::swap(image.pixels[i], image.pixels[i + 2]);
    }
    return image;
}

Renderer::Renderer(bool none_found) : in_(std::make_unique<Inside>()) { in_->none_found = none_found; }

Renderer::~Renderer() {
    on_lost({});
    in_->stop();
}

bool Renderer::start(const Window &window) {
    in_->window = window;
    return in_->start();
}

const Problem &Renderer::problem() const { return in_->problem; }

const Device *Renderer::device() const { return in_->device_info ? &*in_->device_info : nullptr; }

bool Renderer::draw(const Scene &scene, const View &view, Image *copy) {
    if (!in_->ready() && !in_->start())
        return false;
    if (!in_->surface)
        return in_->fail("There is no window to draw into.", "");
    if (view.size.width < 1 || view.size.height < 1)
        return true;
    for (int attempt = 0; attempt < 2; ++attempt) {
        in_->configure(view.size);
        wgpu::SurfaceTexture now;
        in_->surface.GetCurrentTexture(&now);
        if (now.status == wgpu::SurfaceGetCurrentTextureStatus::SuccessOptimal ||
            now.status == wgpu::SurfaceGetCurrentTextureStatus::SuccessSuboptimal) {
            const std::uint32_t width = now.texture.GetWidth(), height = now.texture.GetHeight();
            in_->draw(now.texture.CreateView(), width, height, scene, view);
            if (copy) {
                if (!in_->can_copy)
                    return in_->fail("The window's surface cannot be read.", "It has no CopySrc usage.");
                auto image = in_->read(now.texture, width, height);
                if (!image)
                    return false;
                *copy = std::move(*image);
            }
            in_->surface.Present();
            in_->instance.ProcessEvents();
            return true;
        }
        in_->surface_width = 0; // the window changed meanwhile: fit the surface again
        if (in_->mail->lost && !in_->start())
            return false;
    }
    return in_->fail("The window cannot be drawn into at the moment.", "GetCurrentTexture failed twice.");
}

std::optional<Image> Renderer::picture(const Scene &scene, const View &view) {
    if (!in_->ready() && !in_->start())
        return std::nullopt;
    const auto width = static_cast<std::uint32_t>(std::max(view.size.width, 1.0));
    const auto height = static_cast<std::uint32_t>(std::max(view.size.height, 1.0));
    wgpu::TextureDescriptor settings;
    settings.usage = wgpu::TextureUsage::RenderAttachment | wgpu::TextureUsage::CopySrc;
    settings.size = {width, height};
    settings.format = in_->format;
    const wgpu::Texture texture = in_->device.CreateTexture(&settings);
    in_->draw(texture.CreateView(), width, height, scene, view);
    return in_->read(texture, width, height);
}

void Renderer::on_lost(std::function<void()> tell) {
    in_->tell = std::move(tell);
    const std::lock_guard lock(in_->mail->guard);
    in_->mail->tell = in_->tell;
}

void Renderer::lose_device() {
    if (in_->device)
        in_->device.Destroy();
}

int Renderer::starts() const { return in_->starts; }

std::vector<std::string> Renderer::mistakes() const {
    const std::lock_guard lock(in_->mail->guard);
    return in_->mail->mistakes;
}

} // namespace render
