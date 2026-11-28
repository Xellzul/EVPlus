#version 450
// The view shown smaller than drawn: each pixel the average of the texels under it, each weighted by how much of
// the pixel it covers. The pixel's size in texels comes from the coordinate's derivatives; the caller keeps it
// below kMaxSpan.

layout(location = 0) in vec4 v_color;
layout(location = 1) in vec2 v_uv;
layout(location = 0) out vec4 o_color;

layout(set = 2, binding = 0) uniform sampler2D u_view;

const int kMaxSpan = 8;     // texels read on each axis at most

void main()
{
    ivec2 size = textureSize(u_view, 0);
    vec2 at = v_uv * vec2(size);
    vec2 span = vec2(abs(dFdx(at.x)) + abs(dFdy(at.x)), abs(dFdx(at.y)) + abs(dFdy(at.y)));
    vec2 lo = at - span * 0.5;
    vec2 hi = at + span * 0.5;
    ivec2 first = ivec2(floor(lo));
    ivec2 last = min(ivec2(ceil(hi)) - 1, first + (kMaxSpan - 1));
    vec3 sum = vec3(0.0);
    float total = 0.0;

    for (int y = first.y; y <= last.y; y++) {
        float wy = min(float(y + 1), hi.y) - max(float(y), lo.y);
        for (int x = first.x; x <= last.x; x++) {
            float w = wy * (min(float(x + 1), hi.x) - max(float(x), lo.x));
            sum += texelFetch(u_view, clamp(ivec2(x, y), ivec2(0), size - 1), 0).rgb * w;
            total += w;
        }
    }
    o_color = vec4(total > 0.0 ? sum / total * v_color.rgb : vec3(0.0), 1.0);
}
