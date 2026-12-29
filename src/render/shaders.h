/**
 * @file
 * The programs that run on the graphics device, in WGSL.
 */
#pragma once

namespace render {

/** Faces, lines and what lies over the model. Sizes are in pixels, places in millimetres. */
inline constexpr char SHADERS[] = R"(
struct View {
    matrix: mat4x4f,
    size: vec4f,    // width, height
    right: vec4f,   // the axes of the screen in the model
    up: vec4f,
    back: vec4f,
    eye: vec4f,     // w: 1 in perspective, 0 when orthographic
    pixel: vec4f,   // x: millimetres per pixel, in perspective for each millimetre of depth; y: a dash with its gap, in millimetres
    cut: vec4f,     // all in front of this plane is hidden: its normal, and w: its distance from the origin
};
struct Paint {
    colour: vec4f,
    shape: vec4f,   // x: width of a line, y: how far it stands out towards the eye, z: 1 for a lit surface,
                    // w: 1 for what the plane cuts, 2 for a cut face, whose hatching has x: its step, y: the width of its lines,
                    // 3 for dashes along the edges of what the plane cuts
};
@group(0) @binding(0) var<uniform> view: View;
@group(0) @binding(1) var<uniform> paint: Paint;
struct Stand { x: vec4f, y: vec4f, z: vec4f }; // the rows of a turn, each with the shift along its axis
@group(0) @binding(2) var<uniform> stand: Stand;

// Where a point of the mesh stands in space.
fn standing(p: vec3f) -> vec3f {
    let q = vec4f(p, 1);
    return vec3f(dot(stand.x, q), dot(stand.y, q), dot(stand.z, q));
}

fn to_eye(place: vec3f) -> vec3f {
    return select(view.back.xyz, normalize(view.eye.xyz - place), view.eye.w > 0.5);
}

// How far a place is in front of the plane of the section.
fn ahead(place: vec3f) -> f32 { return dot(view.cut.xyz, place) - view.cut.w; }

struct Surface {
    @invariant @builtin(position) at: vec4f,
    @location(0) normal: vec3f,
    @location(1) place: vec3f,
};

@vertex fn surface_points(@location(0) point: vec3f, @location(1) normal: vec3f) -> Surface {
    let place = standing(point);
    let turned = vec3f(dot(stand.x.xyz, normal), dot(stand.y.xyz, normal), dot(stand.z.xyz, normal));
    return Surface(view.matrix * vec4f(place, 1), turned, place);
}

// A lamp that moves with the camera, up and to the left of it, so that the faces of a box differ in every view.
@fragment fn surface_colour(in: Surface) -> @location(0) vec4f {
    if (paint.shape.w == 1 && ahead(in.place) > 0) { discard; }
    var light = 1.0;
    if (paint.shape.z > 0.5) {
        var normal = normalize(in.normal);
        if (dot(normal, to_eye(in.place)) < 0) { normal = -normal; }
        let lamp = normalize(-0.35 * view.right.xyz + 0.55 * view.up.xyz + 0.75 * view.back.xyz);
        light = 0.72 + 0.28 * max(dot(normal, lamp), 0.0);
    }
    if (paint.shape.w == 2) { // lines from the lower left to the upper right, on the screen
        let across = fract((in.at.x + in.at.y) * 0.70711 / paint.shape.x) * paint.shape.x;
        let away = abs(across - 0.5 * paint.shape.x);
        light *= 1 - 0.55 * clamp(0.5 * paint.shape.y - away + 0.5, 0.0, 1.0);
    }
    return vec4f(paint.colour.rgb * light * paint.colour.a, paint.colour.a);
}

struct Line {
    @builtin(position) at: vec4f,
    @location(0) @interpolate(linear) along: vec2f, // pixels along and across, from the start
    @location(1) @interpolate(flat) length: f32,
    @location(2) of_edge: f32, // millimetres from the start of the edge
};

fn nearer(place: vec3f) -> vec4f {
    let deep = select(1.0, dot(view.eye.xyz - place, view.back.xyz), view.eye.w > 0.5);
    return view.matrix * vec4f(place + to_eye(place) * (paint.shape.y * view.pixel.x * max(deep, 0.0)), 1);
}

@vertex fn line_points(@builtin(vertex_index) index: u32, @location(0) first: vec3f, @location(1) last: vec3f,
                       @location(2) before: f32) -> Line {
    let start = standing(first);
    let end = standing(last);
    var from_place = start;
    var to_place = end;
    if (paint.shape.w == 1 || paint.shape.w == 3) { // only the part behind the plane of the section
        let ahead_a = ahead(start);
        let ahead_b = ahead(end);
        if (ahead_a > 0 && ahead_b > 0) { return Line(vec4f(0, 0, 2, 1), vec2f(0), 0, 0); }
        if (ahead_a > 0) { from_place = mix(start, end, ahead_a / (ahead_a - ahead_b)); }
        if (ahead_b > 0) { to_place = mix(end, start, ahead_b / (ahead_b - ahead_a)); }
    }
    var from_mm = before + distance(start, from_place);
    var to_mm = before + distance(start, to_place);
    var a = nearer(from_place);
    var b = nearer(to_place);
    // Nothing in front of the near plane, where z = w; behind the eye the place on the screen would be wrong.
    let over_a = a.z - a.w;
    let over_b = b.z - b.w;
    if (over_a > 0 && over_b <= 0) {
        a = mix(a, b, over_a / (over_a - over_b));
        from_mm = mix(from_mm, to_mm, over_a / (over_a - over_b));
    }
    if (over_b > 0 && over_a <= 0) {
        b = mix(b, a, over_b / (over_b - over_a));
        to_mm = mix(to_mm, from_mm, over_b / (over_b - over_a));
    }
    if (over_a > 0 && over_b > 0) { return Line(vec4f(0, 0, 2, 1), vec2f(0), 0, 0); }

    let half = 0.5 * view.size.xy;
    let from_px = a.xy / a.w * half;
    let to_px = b.xy / b.w * half;
    let span = distance(from_px, to_px);
    let along = select(vec2f(1, 0), (to_px - from_px) / max(span, 1e-6), span > 1e-3);
    let across = vec2f(-along.y, along.x);
    let reach = 0.5 * paint.shape.x + 1;
    let corners = array(vec2f(0, -1), vec2f(1, -1), vec2f(0, 1), vec2f(0, 1), vec2f(1, -1), vec2f(1, 1));
    let corner = corners[index];
    let ahead = corner.x * 2 - 1;
    let place = mix(from_px, to_px, corner.x) + (along * ahead + across * corner.y) * reach;
    let end_point = select(a, b, corner.x > 0.5);
    return Line(vec4f(place / half * end_point.w, end_point.z, end_point.w),
                vec2f(corner.x * span + ahead * reach, corner.y * reach), span, select(from_mm, to_mm, corner.x > 0.5));
}

// The part of the pixel that is within half the width of the line.
@fragment fn line_colour(in: Line) -> @location(0) vec4f {
    if (paint.shape.w == 3 && fract(in.of_edge / view.pixel.y) > 0.5) { discard; }
    let away = distance(in.along, vec2f(clamp(in.along.x, 0.0, in.length), 0));
    let covered = clamp(0.5 * paint.shape.x - away + 0.5, 0.0, 1.0) * paint.colour.a;
    if (covered <= 0) { discard; }
    return vec4f(paint.colour.rgb * covered, covered);
}

@group(1) @binding(0) var image: texture_2d<f32>;
struct Flat {
    @builtin(position) at: vec4f,
    @location(0) @interpolate(linear) texel: vec2f,
    @location(1) @interpolate(flat) colour: vec4f,
};

@vertex fn flat_points(@builtin(vertex_index) index: u32, @location(0) place: vec4f, @location(1) colour: vec4f) -> Flat {
    let corners = array(vec2f(0, 0), vec2f(0, 1), vec2f(1, 0), vec2f(1, 0), vec2f(0, 1), vec2f(1, 1));
    let at = mix(place.xy, place.zw, corners[index]) / view.size.xy;
    return Flat(vec4f(at.x * 2 - 1, 1 - at.y * 2, 1, 1), corners[index] * vec2f(textureDimensions(image)), colour);
}

@fragment fn flat_colour(in: Flat) -> @location(0) vec4f {
    let last = vec2i(textureDimensions(image)) - 1;
    return textureLoad(image, clamp(vec2i(floor(in.texel)), vec2i(0), last), 0) * in.colour;
}
)";

} // namespace render
