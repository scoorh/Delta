#ifndef light_culling_glsl
#define light_culling_glsl


#if defined(light_culling_pipeline_layout) || defined(light_accumulator_pipeline_layout)
layout(push_constant) uniform push_constant_t
{
    uvec2 resolution;
    uvec2 grid_size;
    uint light_index_capacity;
    uint light_count;
    uint directional_light_count;
    float slice_scale;
    float slice_inverse_scale;
#ifdef light_accumulator_pipeline_layout
    float hdr_exposure;
    vec2 output_to_render_scale;
#endif
};


uint light_local_count() { return light_count - directional_light_count; }
uint light_mask_word_count() { return (light_local_count() + 31u) >> 5u; }
uint light_tile_count() { return grid_size.x * grid_size.y; }
uint light_cluster_count() { return light_tile_count() * light_culling_slice_count; }
uint light_tile_index(uvec2 tile, uvec2 _grid_size) { return tile.x + tile.y * _grid_size.x; }
uvec2 light_tile_coord(uint index, uvec2 _grid_size) { return uvec2(index % _grid_size.x, index / _grid_size.x); }
uint light_cluster_index(uvec3 cluster, uvec2 _grid_size) { return cluster.x + cluster.y * _grid_size.x + cluster.z * _grid_size.x * _grid_size.y; }

uvec3 light_cluster_coord(uint index, uvec2 _grid_size)
{
    uint tile_count = _grid_size.x * _grid_size.y;

    return uvec3(
        index % _grid_size.x,
        (index / _grid_size.x) % _grid_size.y,
        index / tile_count
    );
}

uint light_depth_to_slice(float depth)
{
    return uint(clamp(
        -log2(depth) * slice_scale,
        0.0,
        float(light_culling_slice_count - 1u)
    ));
}

float light_slice_to_z(uint slice)
{
    return camera_near_z() * exp2(float(slice) * slice_inverse_scale);
}

uint fragment_light_cluster_index(vec2 pixel, float depth)
{
    uvec2 tile = uvec2(pixel) >> light_culling_tile_shift;
    uint slice = light_depth_to_slice(depth);
    return light_cluster_index(uvec3(tile, slice), grid_size);
}

#endif


struct light_cluster_t
{
    uint offset;
    uint count;
};


#if defined(light_tile_culling) || defined(light_cluster_compaction)
layout(std430, set = light_tile_mask_ssbo_set, binding = light_tile_mask_ssbo_binding)
light_tile_mask_ssbo_access buffer light_tile_mask_ssbo_t
{
    uint tile_masks[];
};
#endif


#if defined(light_slice_culling) || defined(light_cluster_compaction)
layout(std430, set = light_slice_mask_ssbo_set, binding = light_slice_mask_ssbo_binding)
light_slice_mask_ssbo_access buffer light_slice_mask_ssbo_t
{
    uint slice_masks[];
};
#endif


#if defined(light_cluster_compaction) || defined(light_accumulator_pipeline_layout)
layout(std430, set = light_cluster_ssbo_set, binding = light_cluster_ssbo_binding)
light_cluster_ssbo_access buffer light_cluster_ssbo_t
{
    light_cluster_t light_clusters[];
};

layout(std430, set = light_index_ssbo_set, binding = light_index_ssbo_binding)
light_index_ssbo_access buffer light_index_ssbo_t
{
    uint light_indices[];
};
#endif


#ifdef light_cluster_compaction
layout(std430, set = light_index_counter_ssbo_set, binding = light_index_counter_ssbo_binding)
light_index_counter_ssbo_access buffer light_index_counter_ssbo_t
{
    uint light_index_counter;
};
#endif


#endif
