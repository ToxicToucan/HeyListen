// (fork, 2026-11-26) Adapted from Triforce ecb4d5cc9 (v0.8.3), gpu/vk/shaders/smaa_setup.glsl, GPL-3.0-or-later,
// git.triforceproject.com/triforce/source; credit to the Triforce developers. As is: in this fork gpu/vk/vk_aa.cpp runs it (Evil HD's SMAA Ultra).
// (Triforce) Settings and resources shared by the SMAA passes (gpu/vk/vk_aa.cpp; smaa_edge.comp, smaa_weight.comp,
// smaa_blend.comp). After NX2navi's shaders/smaa_setup.glsl. SMAA.hlsl (third_party/smaa, MIT: its PROVENANCE.md) is the SMAA
// reference implementation, unmodified, found through glslangValidator's -I; its pixel- and vertex-shader functions run here
// inside compute shaders, one invocation a pixel, with the texture coordinate of the pixel's centre. Its "discard" of a pixel
// without edges becomes nothing: the edge pass then stores the zero edges it found, which is what the next pass reads for
// such a pixel anyway. (The pass that includes this asks for GL_GOOGLE_include_directive first.)
layout(local_size_x = 8, local_size_y = 8) in;
layout(push_constant) uniform Push {
    vec4 metrics;   // (1 / width, 1 / height, width, height)
} pc;
#define SMAA_RT_METRICS pc.metrics
#define SMAA_GLSL_4 1
#define SMAA_PRESET_ULTRA 1
#define discard
#include "SMAA.hlsl"

// (the pixel this invocation works on and its centre's texture coordinate; false past the image's edge)
bool smaa_pixel(out ivec2 p, out vec2 uv) {
    p = ivec2(gl_GlobalInvocationID.xy);
    uv = (vec2(p) + 0.5) * pc.metrics.xy;
    return p.x < int(pc.metrics.z) && p.y < int(pc.metrics.w);
}
