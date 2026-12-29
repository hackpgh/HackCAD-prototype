#include "renderer.h"

#include "detail.h"
#include "renderer_inside.h"
#include "shaders.h"

#include <webgpu/webgpu_cpp.h>

#ifdef _WIN32
#include <windows.h>

#include <dawn/native/DawnNative.h>
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace render {
namespace {

constexpr std::uint64_t PATIENCE = 30'000'000'000; // nanoseconds; a slow software device needs some of them to start
constexpr wgpu::TextureFormat DEPTH = wgpu::TextureFormat::Depth32Float;
constexpr std::uint32_t SAMPLES = 4; // per pixel, for smooth edges

/** What the device answers. Shared with the callback, which can still come after nobody waits any more: when the instance goes. */
template <class T> struct Answer {
    T value{};
    std::string said;
};

std::string text(wgpu::StringView view) { return std::string(std::string_view(view)); }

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
        const auto answer = std::make_shared<Answer<wgpu::Adapter>>();
        instance.WaitAny(instance.RequestAdapter(&options, wgpu::CallbackMode::WaitAnyOnly,
                                                 [answer](wgpu::RequestAdapterStatus, wgpu::Adapter found, wgpu::StringView message) {
                                                     *answer = {std::move(found), text(message)};
                                                 }),
                         PATIENCE);
        adapter = std::move(answer->value);
        said += (said.empty() ? "" : " ") + answer->said;
    }
    if (!adapter)
        return fail(no_device, said);

    wgpu::AdapterInfo info;
    adapter.GetInfo(&info);
    const std::string name = text(info.device), driver = text(info.description);

    wgpu::Device made = request_device(adapter, said);
    if (!made)
        return fail("The graphics device \"" + name + "\" could not be started.", driver + ": " + said);
    device = std::move(made);
    queue = device.GetQueue();

    device_info = Device{info.backendType == wgpu::BackendType::Metal    ? System::metal
                         : info.backendType == wgpu::BackendType::D3D12  ? System::direct3d12
                         : info.backendType == wgpu::BackendType::Vulkan ? System::vulkan
                                                                         : System::other,
                         name, driver, info.adapterType == wgpu::AdapterType::CPU};

    if (!choose_format(adapter, name, driver))
        return false;
    make_pipelines();
    return true;
}

/** Picks the 8-bit format that the window's surface and the device agree on; false, with the problem told, if there is none. */
bool Renderer::Inside::choose_format(const wgpu::Adapter &adapter, const std::string &name, const std::string &driver) {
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
    return true;
}

/** Asks the adapter for a device, with the mail that tells of its loss and mistakes; empty if none comes, and then `said` why. */
wgpu::Device Renderer::Inside::request_device(const wgpu::Adapter &adapter, std::string &said) {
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
    const auto answer = std::make_shared<Answer<wgpu::Device>>();
    instance.WaitAny(adapter.RequestDevice(&settings, wgpu::CallbackMode::WaitAnyOnly,
                                           [answer](wgpu::RequestDeviceStatus, wgpu::Device found, wgpu::StringView message) {
                                               *answer = {std::move(found), text(message)};
                                           }),
                     PATIENCE);
    said = answer->said;
    return std::move(answer->value);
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

    std::array<wgpu::BindGroupLayoutEntry, 3> entries;
    for (std::uint32_t i = 0; i < entries.size(); ++i) {
        entries[i].binding = i;
        entries[i].visibility = wgpu::ShaderStage::Vertex | wgpu::ShaderStage::Fragment;
        entries[i].buffer.type = wgpu::BufferBindingType::Uniform;
        entries[i].buffer.hasDynamicOffset = i > 0;
    }
    wgpu::BindGroupLayoutDescriptor layout_settings;
    layout_settings.entryCount = entries.size();
    layout_settings.entries = entries.data();
    paint_layout = device.CreateBindGroupLayout(&layout_settings);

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
                          std::span<const wgpu::VertexAttribute> attributes, std::uint64_t stride, bool writes_depth, int push_back,
                          wgpu::CompareFunction shown = wgpu::CompareFunction::GreaterEqual) { // 1 is near, 0 far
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
        depth.depthCompare = shown;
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
    const std::array piece_of_edge{two_points[0], two_points[1], attribute(wgpu::VertexFormat::Float32, 24, 2)};
    const std::array two_fours{attribute(wgpu::VertexFormat::Float32x4, 0, 0), attribute(wgpu::VertexFormat::Float32x4, 16, 1)};
    surfaces = make("surface_points", "surface_colour", plain, false, two_points, sizeof(Body::Vertex), true, 1);
    glass = make("surface_points", "surface_colour", plain, false, two_points, sizeof(Body::Vertex), false, 1);
    through = make("surface_points", "surface_colour", plain, false, two_points, sizeof(Body::Vertex), false, 0, wgpu::CompareFunction::Always);
    target.blend = nullptr;
    target.writeMask = wgpu::ColorWriteMask::None;
    depths = make("surface_points", "surface_colour", plain, false, two_points, sizeof(Body::Vertex), true, 1);
    target.blend = &blend;
    target.writeMask = wgpu::ColorWriteMask::All;
    lines = make("line_points", "line_colour", plain, true, piece_of_edge, sizeof(Body::Segment), false, 0);
    over = make("line_points", "line_colour", plain, true, piece_of_edge, sizeof(Body::Segment), false, 0, wgpu::CompareFunction::Always);
    flats = make("flat_points", "flat_colour", with_image, true, two_fours, sizeof(FlatData), false, 0);

    make_buffers();
}

/** Makes the buffers that the shaders read, and what binds them. */
void Renderer::Inside::make_buffers() {
    const auto room = [&](std::uint64_t size) {
        wgpu::BufferDescriptor settings;
        settings.usage = wgpu::BufferUsage::Uniform | wgpu::BufferUsage::CopyDst;
        settings.size = size;
        return device.CreateBuffer(&settings);
    };
    view_buffer = room(sizeof(ViewData));
    paint_buffer = room(sizeof(PaintData) * paint_room);
    stand_buffer = room(sizeof(StandData) * stand_room);
    std::array<wgpu::BindGroupEntry, 3> bound;
    bound[0].binding = 0;
    bound[0].buffer = view_buffer;
    bound[0].size = sizeof(ViewData);
    bound[1].binding = 1;
    bound[1].buffer = paint_buffer;
    bound[1].size = sizeof(PaintData);
    bound[2].binding = 2;
    bound[2].buffer = stand_buffer;
    bound[2].size = sizeof(StandData);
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


/** Makes the textures that are drawn into the size of the picture. */
void Renderer::Inside::resize_canvas(std::uint32_t width, std::uint32_t height) {
    if (canvas.width == width && canvas.height == height)
        return;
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

/** Writes the view and the paints, which the shaders read. */
void Renderer::Inside::write_tables(const Scene &scene, const View &view) {
    const auto paint = paint_table(scene, view);
    const auto standing = stand_table(scene);
    if (paint.size() > paint_room || standing.size() > stand_room) { // more bodies with a colour or a place of their own than before
        paint_room = std::max(paint_room, 2 * paint.size());
        stand_room = std::max(stand_room, 2 * standing.size());
        make_buffers();
    }
    own_paints.clear();
    for (const auto &[id, colour] : view.colours)
        own_paints.emplace(id, LOOKS + BODY_PAINTS * own_paints.size());
    stands.clear();
    for (const auto &[id, body] : scene.bodies())
        if (!body.at.stays())
            stands.emplace(id, stands.size() + 1);
    queue.WriteBuffer(stand_buffer, 0, standing.data(), standing.size() * sizeof(StandData));
    const ViewData data = view_data(scene, view);
    queue.WriteBuffer(view_buffer, 0, &data, sizeof data);
    queue.WriteBuffer(paint_buffer, 0, paint.data(), paint.size() * sizeof(PaintData));
}

/** Records one render pass, into the canvas and from there into the target, and submits it. */
void Renderer::Inside::record_pass(const wgpu::TextureView &target, const Scene &scene, const View &view,
                                   const std::vector<Marked> &marked, const Dots &dots, std::size_t flats) {
    wgpu::RenderPassColorAttachment colour;
    colour.view = canvas.colour;
    colour.resolveTarget = target;
    colour.loadOp = wgpu::LoadOp::Clear;
    colour.storeOp = wgpu::StoreOp::Discard;
    colour.clearValue = {view.style.background.red, view.style.background.green, view.style.background.blue, 1};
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

    const Pen pen{*this, pass, scene, view, marked};
    pen.faces();
    pen.edges();
    pen.layers();
    pen.dots(dots);
    pen.flats(flats);
    pass.End();
    const wgpu::CommandBuffer commands = encoder.Finish();
    queue.Submit(1, &commands);
}

void Renderer::Inside::draw(const wgpu::TextureView &target, std::uint32_t width, std::uint32_t height, const Scene &whole,
                            const View &wanted) {
    // While the camera moves, lighter meshes where the model has too many triangles (R-APP-912 C2 to C4).
    const std::optional<Lightened> light = wanted.moving ? std::optional(lighten(whole, wanted.camera, wanted.size)) : std::nullopt;
    const Scene &scene = light ? light->scene : whole;
    const std::optional<View> in_display = dressed(scene, wanted);
    const View &view = in_display ? *in_display : wanted;
    frame = {.triangles = 0, .lighter = light ? light->lighter : 0, .bodies = {}};
    for (const auto &[id, body] : scene.bodies()) {
        frame.triangles += body->triangles.size() / 3;
        frame.bodies.push_back(id);
    }
    resize_canvas(width, height);
    write_tables(scene, view);
    // The dots at marked corners, all from one buffer.
    const std::vector<Marked> marked = marked_items(scene, view);
    const Dots dots = corner_dots(scene, marked);
    refill(extra_buffer, wgpu::BufferUsage::Vertex, dots.corners.data(), dots.corners.size() * sizeof(Body::Segment));
    const std::vector<FlatData> flat = flat_shapes(view);
    refill(flat_buffer, wgpu::BufferUsage::Vertex, flat.data(), flat.size() * sizeof(FlatData));

    for (auto &[key, mine] : bodies)
        mine.used = false;
    for (auto &[key, mine] : images)
        mine.used = false;
    record_pass(target, scene, view, marked, dots, flat.size());
    if (light) // the full meshes stay on the device for when the camera stops
        for (const auto &[id, body] : whole.bodies())
            if (const auto kept = bodies.find(body.body.get()); kept != bodies.end())
                kept->second.used = true;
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

    const auto answer = std::make_shared<Answer<bool>>();
    instance.WaitAny(buffer.MapAsync(wgpu::MapMode::Read, 0, settings.size, wgpu::CallbackMode::WaitAnyOnly,
                                     [answer](wgpu::MapAsyncStatus status, wgpu::StringView message) {
                                         *answer = {status == wgpu::MapAsyncStatus::Success, text(message)};
                                     }),
                     PATIENCE);
    if (!answer->value) {
        fail("The picture could not be fetched from the graphics device.", answer->said);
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

const Frame &Renderer::last_frame() const { return in_->frame; }

std::vector<std::string> Renderer::mistakes() const {
    const std::lock_guard lock(in_->mail->guard);
    return in_->mail->mistakes;
}

} // namespace render
