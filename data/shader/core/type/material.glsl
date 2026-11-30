#ifndef MATERIAL_GLSL
#define MATERIAL_GLSL


const float min_roughness = 0.045;
const uint invalid_material_idx = 0xffffu;


struct material_t
{
    uvec2 color;
    uvec2 shadow_tint;
    float shadow_threshold;
    float shadow_softness;
    uvec2 outline_color;
    vec2 outline_depth_threshold_sq;
    uint packed1;
    uint _pad1;
};


layout(set = MATERIAL_SSBO_SET, binding = MATERIAL_SSBO_BINDING)
MATERIAL_SSBO_ACCESS buffer material_ssbo_t
{
    material_t materials[];
};


float material_shadow_threshold(uint i) { return materials[i].shadow_threshold; }
float material_shadow_softness(uint i) { return materials[i].shadow_softness; }
vec2 material_outline_depth_threshold_sq(uint i) { return materials[i].outline_depth_threshold_sq; }
uint material_outline_priority(uint i) { return materials[i].packed1 & 0x0000ffffu; }
uint material_outline_group(uint i) { return (materials[i].packed1 & 0xffff0000u) >> 16; }

vec4 material_color(uint i)
{
    return vec4(unpackHalf2x16(materials[i].color.x),
                unpackHalf2x16(materials[i].color.y));
}

vec4 material_shadow_tint(uint i)
{
    return vec4(unpackHalf2x16(materials[i].shadow_tint.x),
                unpackHalf2x16(materials[i].shadow_tint.y));
}

vec4 material_outline_color(uint i)
{
    return vec4(unpackHalf2x16(materials[i].outline_color.x),
                unpackHalf2x16(materials[i].outline_color.y));
}


#endif