#ifndef HELPER_GLSL
#define HELPER_GLSL


#ifndef _EXTENSIONS_
#extension GL_ARB_separate_shader_objects : enable
#extension GL_EXT_nonuniform_qualifier : enable
#extension GL_EXT_samplerless_texture_functions : require
#define _EXTENSIONS_
#endif


const uint color_attachment_image_idx = 0;
const uint normal_attachment_image_idx = 1;
const uint mraos_attachment_image_idx = 2;
const uint material_attachment_image_idx = 3;
const uint interaction_attachment_image_idx = 4;
const uint depth_attachment_image_idx = 5;


const float inverse_255 = 1.0 / 255.0;
const float pi = 3.14159265358979323846;
const float inverse_pi = 0.31830988618379067154;
const uint compute_wave_size = 32;


#ifdef DRAW_MESH_PIPELINE
#define FRAME_UNIFORM_SET 0
#define FRAME_UNIFORM_BINDING  0
#define MATERIAL_SSBO_SET 0
#define MATERIAL_SSBO_BINDING 1
#define SAMPLED_IMAGE_ARRAY_SET 2
#define SAMPLED_IMAGE_ARRAY_BINDING 0
#define SAMPLER_ARRAY_SET 2
#define SAMPLER_ARRAY_BINDING 1
#endif

#ifdef LIGHT_ACCUMULATOR_PIPELINE
#define FRAME_UNIFORM_SET 0
#define FRAME_UNIFORM_BINDING 0
#define MATERIAL_SSBO_SET 0
#define MATERIAL_SSBO_BINDING 1
#define SAMPLED_IMAGE_ARRAY_SET 1
#define SAMPLED_IMAGE_ARRAY_BINDING 0
#define SAMPLER_ARRAY_SET 1
#define SAMPLER_ARRAY_BINDING 1
#define LIGHT_SSBO_SET 2
#define LIGHT_SSBO_BINDING 2
#define LIGHT_CLUSTER_SSBO_SET 2
#define LIGHT_CLUSTER_SSBO_BINDING 0
#define LIGHT_CLUSTER_SSBO_ACCESS readonly
#define LIGHT_INDEX_SSBO_SET 2
#define LIGHT_INDEX_SSBO_BINDING 1
#define LIGHT_INDEX_SSBO_ACCESS readonly
#endif

#ifdef LIGHT_PREPARATION_PIPELINE
#define FRAME_UNIFORM_SET 0
#define FRAME_UNIFORM_BINDING 0
#define LIGHT_SSBO_SET 2
#define LIGHT_SSBO_BINDING 2
#define LIGHT_SSBO_ACCESS
#define LIGHT_SSBO_WRITABLE
#define LIGHT_DATA_SSBO_SET 1
#define LIGHT_DATA_SSBO_BINDING 0
#define LIGHT_DATA_SSBO_ACCESS readonly
#endif

#if defined(LIGHT_TILE_CULLING_PIPELINE) || defined(LIGHT_SLICE_CULLING_PIPELINE)
#define FRAME_UNIFORM_SET 0
#define FRAME_UNIFORM_BINDING 0
#define LIGHT_SSBO_SET 2
#define LIGHT_SSBO_BINDING 2
#define LIGHT_TILE_MASK_SSBO_SET 1
#define LIGHT_TILE_MASK_SSBO_BINDING 1
#define LIGHT_TILE_MASK_SSBO_ACCESS writeonly
#define LIGHT_SLICE_MASK_SSBO_SET 1
#define LIGHT_SLICE_MASK_SSBO_BINDING 2
#define LIGHT_SLICE_MASK_SSBO_ACCESS writeonly
#endif

#ifdef LIGHT_CLUSTER_COMPACTION_PIPELINE
#define FRAME_UNIFORM_SET 0
#define FRAME_UNIFORM_BINDING 0
#define LIGHT_TILE_MASK_SSBO_SET 1
#define LIGHT_TILE_MASK_SSBO_BINDING 1
#define LIGHT_TILE_MASK_SSBO_ACCESS readonly
#define LIGHT_SLICE_MASK_SSBO_SET 1
#define LIGHT_SLICE_MASK_SSBO_BINDING 2
#define LIGHT_SLICE_MASK_SSBO_ACCESS readonly
#define LIGHT_CLUSTER_SSBO_SET 2
#define LIGHT_CLUSTER_SSBO_BINDING 0
#define LIGHT_CLUSTER_SSBO_ACCESS writeonly
#define LIGHT_INDEX_SSBO_SET 2
#define LIGHT_INDEX_SSBO_BINDING 1
#define LIGHT_INDEX_SSBO_ACCESS writeonly
#define LIGHT_INDEX_COUNTER_SSBO_SET 1
#define LIGHT_INDEX_COUNTER_SSBO_BINDING 3
#define LIGHT_INDEX_COUNTER_SSBO_ACCESS
#endif


#ifndef FRAME_UNIFORM_ACCESS
#define FRAME_UNIFORM_ACCESS readonly
#endif

#ifndef MATERIAL_SSBO_ACCESS
#define MATERIAL_SSBO_ACCESS readonly
#endif

#if defined(LIGHT_SSBO_WRITABLE) && !defined(LIGHT_SSBO_ACCESS)
#define LIGHT_SSBO_ACCESS
#endif
#ifndef LIGHT_SSBO_ACCESS
#define LIGHT_SSBO_ACCESS readonly
#endif


vec2 encode_octahedral_normal(vec3 normal);
vec3 decode_octahedral_normal(vec2 encoded);


#ifdef DRAW_MESH_PIPELINE
layout(location = 0) out vec4 out_color_attachment;
layout(location = 1) out vec4 out_mraos_attachment;
layout(location = 2) out uint out_material_attachment;
layout(location = 3) out vec2 out_view_normal_attachment;
layout(location = 4) out uint out_interaction_attachment;

void set_color_attachment(vec4 c) { out_color_attachment = c; }
void set_mraos_attachment(vec4 c) { out_mraos_attachment = c; }
void set_material_attachment(uint c) { out_material_attachment = c; }
void set_view_normal_attachment(vec3 c) { out_view_normal_attachment = encode_octahedral_normal(c); }
void set_interaction_attachment(uint c) { out_interaction_attachment = c; }
#endif


#ifdef LIGHT_ACCUMULATOR_PIPELINE
layout(location = 0) out vec4 out_color_attachment;

void set_color_attachment(vec4 c) { out_color_attachment = c; }
#endif


vec2 encode_octahedral_normal(vec3 normal)
{
    normal /= abs(normal.x) + abs(normal.y) + abs(normal.z);
    vec2 p = normal.xy;
    vec2 folded = (1.0 - abs(p.yx)) * mix(vec2(-1.0), vec2(1.0), greaterThanEqual(p, vec2(0.0)));
    return mix(p, folded, float(normal.z < 0.0));
}


vec3 decode_octahedral_normal(vec2 encoded)
{
    vec3 n = vec3(encoded, 1.0 - abs(encoded.x) - abs(encoded.y));
    float t = max(-n.z, 0.0);
    n.xy += mix(vec2(t), vec2(-t), greaterThanEqual(n.xy, vec2(0.0)));
    return normalize(n);
}


float inverse_lerp(float v, float a, float b)
{
    return (v - a) / (b - a);
}


vec3 aces_tonemap(vec3 color)
{
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;

    return clamp(
        (color * (a * color + b)) /
        (color * (c * color + d) + e),
        0.0,
        1.0
    );
}


ivec2 clamp_pixel(ivec2 p, ivec2 s)
{
    return clamp(p, ivec2(0), s - ivec2(1));
}


bool is_background(float depth)
{
    return depth == 0.0;
}






// ==================================================
// ui instance data
// ==================================================

#ifdef ui_data_descriptor
#define ui_instance_ssbo(_set_, _binding_, _access_) \
struct ui_instance_t { \
    vec4 packed0; \
    uint packed1; \
}; \
layout(set = _set_, binding = _binding_) buffer _access_ ui_instance_ssbo_t { \
    ui_instance_t array[]; \
} _ui_instance_ssbo;

#define position _ui_instance_ssbo.array[gl_InstanceIndex].packed0.xy
#define position_x _ui_instance_ssbo.array[gl_InstanceIndex].packed0.x
#define position_y _ui_instance_ssbo.array[gl_InstanceIndex].packed0.y
#define size _ui_instance_ssbo.array[gl_InstanceIndex].packed0.zw
#define size_x _ui_instance_ssbo.array[gl_InstanceIndex].packed0.z
#define size_y _ui_instance_ssbo.array[gl_InstanceIndex].packed0.w
#define interaction_id (_ui_instance_ssbo.array[gl_InstanceIndex].packed1 & 0xffff)
#endif


// ==================================================
// mesh vertex ssbo
// ==================================================

#ifdef mesh_data_descriptor
#define mesh_vertex_ssbo_array(_set_, _binding_, _access_) \
layout(set = _set_, binding = _binding_) buffer _access_ mesh_vertex_ssbo_array_t { \
    uint array[]; \
} _mesh_vertex_ssbo_array[];

#define local_position_vec3(ssbo_idx) \
    vec3(uintBitsToFloat(_mesh_vertex_ssbo_array[ssbo_idx].array[gl_VertexIndex * 3]), \
         uintBitsToFloat(_mesh_vertex_ssbo_array[ssbo_idx].array[gl_VertexIndex * 3 + 1]), \
         uintBitsToFloat(_mesh_vertex_ssbo_array[ssbo_idx].array[gl_VertexIndex * 3 + 2]))

#define local_position_vec4(ssbo_idx) \
    vec4(uintBitsToFloat(_mesh_vertex_ssbo_array[ssbo_idx].array[gl_VertexIndex * 3]), \
         uintBitsToFloat(_mesh_vertex_ssbo_array[ssbo_idx].array[gl_VertexIndex * 3 + 1]), \
         uintBitsToFloat(_mesh_vertex_ssbo_array[ssbo_idx].array[gl_VertexIndex * 3 + 2]), \
         1.0)

#define local_normal_vec3(ssbo_idx) \
    vec3(uintBitsToFloat(_mesh_vertex_ssbo_array[ssbo_idx].array[gl_VertexIndex * 5]), \
         uintBitsToFloat(_mesh_vertex_ssbo_array[ssbo_idx].array[gl_VertexIndex * 5 + 1]), \
         uintBitsToFloat(_mesh_vertex_ssbo_array[ssbo_idx].array[gl_VertexIndex * 5 + 2]))
#endif




// ==================================================
// mesh instance data
// ==================================================

#if defined(mesh_data_descriptor) || defined(mesh_culling_data_descriptor)
#define mesh_instance_ssbo(_set_, _binding_, _access_) \
struct mesh_instance_t { \
    vec4 packed0; \
    vec4 packed1; \
    vec4 packed2; \
    uint packed3; \
    uint packed4; \
    uint packed5; \
    uint _pad2; \
}; \
layout(set = _set_, binding = _binding_) buffer _access_ mesh_instance_ssbo_t { \
    mesh_instance_t array[]; \
} _mesh_instance_ssbo;

#define vertex_position_ssbo_idx(instance_idx) (_mesh_instance_ssbo.array[instance_idx].packed3 & 0x0000ffffu)
#define vertex_attribute_ssbo_idx(instance_idx) ((_mesh_instance_ssbo.array[instance_idx].packed3 & 0xffff0000u) >> 16)
#define material_idx(instance_idx) (_mesh_instance_ssbo.array[instance_idx].packed4 & 0x0000ffffu)
#define interaction_id(instance_idx) ((_mesh_instance_ssbo.array[instance_idx].packed4 & 0xffff0000u) >> 16)
#define outline_pixel_size(instance_idx) (_mesh_instance_ssbo.array[instance_idx].packed5 & 0x000000ffu)

#define world_position(instance_idx, position) \
    vec3(dot(_mesh_instance_ssbo.array[instance_idx].packed0, position), \
         dot(_mesh_instance_ssbo.array[instance_idx].packed1, position), \
         dot(_mesh_instance_ssbo.array[instance_idx].packed2, position))

#define world_normal(instance_idx, normal) \
    vec3(dot(_mesh_instance_ssbo.array[instance_idx].packed0.xyz, normal), \
         dot(_mesh_instance_ssbo.array[instance_idx].packed1.xyz, normal), \
         dot(_mesh_instance_ssbo.array[instance_idx].packed2.xyz, normal))

#endif


// ==================================================
// indirect draw data
// ==================================================

#if defined(mesh_data_descriptor) || defined(mesh_culling_data_descriptor)
#define mesh_instance_index_ssbo(_set_, _binding_, _access_) \
struct mesh_instance_index_t { \
    uint index; \
}; \
layout(set = _set_, binding = _binding_) buffer _access_ mesh_instance_index_ssbo_t { \
    mesh_instance_index_t array[]; \
} _mesh_instance_index_ssbo;

#define draw_instance_index(instance_idx) _mesh_instance_index_ssbo.array[instance_idx].index
#endif


#ifdef mesh_culling_data_descriptor
#define mesh_indirect_draw_cmd_data_ssbo(_set_, _binding_, _access_) \
struct mesh_indirect_draw_cmd_data_t { \
    uint initial_instance_count; \
}; \
layout(set = _set_, binding = _binding_) buffer _access_ mesh_indirect_draw_cmd_data_ssbo_t { \
    mesh_indirect_draw_cmd_data_t array[]; \
} _mesh_indirect_draw_cmd_data_ssbo;

#define draw_initial_instance_count(idx) _mesh_indirect_draw_cmd_data_ssbo.array[idx].initial_instance_count
#endif


#ifdef mesh_culling_data_descriptor
#define mesh_indirect_draw_cmd_ssbo(_set_, _binding_, _access_) \
struct mesh_indirect_draw_cmd_t { \
    uint index_count; \
    uint instance_count; \
    uint first_index; \
    uint vertex_offset; \
    uint first_instance; \
}; \
layout(set = _set_, binding = _binding_) buffer _access_ mesh_indirect_draw_cmd_ssbo_t { \
    mesh_indirect_draw_cmd_t array[]; \
} _mesh_indirect_draw_cmd_ssbo;

#define draw_index_count(idx) _mesh_indirect_draw_cmd_ssbo.array[idx].index_count
#define draw_instance_count(idx) _mesh_indirect_draw_cmd_ssbo.array[idx].instance_count
#define draw_first_index(idx) _mesh_indirect_draw_cmd_ssbo.array[idx].first_index
#define draw_vertex_offset(idx) _mesh_indirect_draw_cmd_ssbo.array[idx].vertex_offset
#define draw_first_instance(idx) _mesh_indirect_draw_cmd_ssbo.array[idx].first_instance
#endif




#endif