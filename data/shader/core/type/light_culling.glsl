#ifndef LIGHT_CULLING_GLSL
#define LIGHT_CULLING_GLSL


const uint tile_shift = 5;
const uint tile_size = 1 << tile_shift;
const uint slice_count = 32;

const uint invalid_light_offset = 0xffffffffu;


#if defined(LIGHT_SLICE_CULLING_PIPELINE) \
    || defined(LIGHT_TILE_CULLING_PIPELINE) \
    || defined(LIGHT_CLUSTER_COMPACTION_PIPELINE) \
    || defined(LIGHT_ACCUMULATOR_PIPELINE)
layout(push_constant) uniform push_constant_t
{
    uvec2 resolution;
    uvec2 grid_size;
    uint light_index_capacity;
    uint light_count;
    uint directional_light_count;
    float slice_scale;
    float slice_inverse_scale;
#ifdef LIGHT_ACCUMULATOR_PIPELINE
    float hdr_exposure;
#endif
};


uint light_local_count() { return light_count - directional_light_count; }
uint light_mask_word_count() { return (light_local_count() + 31u) >> 5u; }
uint light_tile_count() { return grid_size.x * grid_size.y; }
uint light_cluster_count() { return light_tile_count() * slice_count; }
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
        float(slice_count - 1u)
    ));
}

float light_slice_to_z(uint slice)
{
    return camera_near_z() * exp2(float(slice) * slice_inverse_scale);
}

uint fragment_light_cluster_index(vec2 pixel, float depth)
{
    uvec2 tile = uvec2(pixel) >> tile_shift;
    uint slice = light_depth_to_slice(depth);
    return light_cluster_index(uvec3(tile, slice), grid_size);
}

#endif


struct light_cluster_t
{
    uint offset;
    uint count;
};


#if defined(LIGHT_TILE_CULLING_PIPELINE) || defined(LIGHT_CLUSTER_COMPACTION_PIPELINE)
layout(std430, set = LIGHT_TILE_MASK_SSBO_SET, binding = LIGHT_TILE_MASK_SSBO_BINDING)
LIGHT_TILE_MASK_SSBO_ACCESS buffer light_tile_mask_ssbo_t
{
    uint tile_masks[];
};
#endif


#if defined(LIGHT_SLICE_CULLING_PIPELINE) || defined(LIGHT_CLUSTER_COMPACTION_PIPELINE)
layout(std430, set = LIGHT_SLICE_MASK_SSBO_SET, binding = LIGHT_SLICE_MASK_SSBO_BINDING)
LIGHT_SLICE_MASK_SSBO_ACCESS buffer light_slice_mask_ssbo_t
{
    uint slice_masks[];
};
#endif


#if defined(LIGHT_CLUSTER_COMPACTION_PIPELINE) || defined(LIGHT_ACCUMULATOR_PIPELINE)
layout(std430, set = LIGHT_CLUSTER_SSBO_SET, binding = LIGHT_CLUSTER_SSBO_BINDING)
LIGHT_CLUSTER_SSBO_ACCESS buffer light_cluster_ssbo_t
{
    light_cluster_t light_clusters[];
};

layout(std430, set = LIGHT_INDEX_SSBO_SET, binding = LIGHT_INDEX_SSBO_BINDING)
LIGHT_INDEX_SSBO_ACCESS buffer light_index_ssbo_t
{
    uint light_indices[];
};
#endif


#ifdef LIGHT_CLUSTER_COMPACTION_PIPELINE
layout(std430, set = LIGHT_INDEX_COUNTER_SSBO_SET, binding = LIGHT_INDEX_COUNTER_SSBO_BINDING)
LIGHT_INDEX_COUNTER_SSBO_ACCESS buffer light_index_counter_ssbo_t
{
    uint light_index_counter;
};
#endif


#endif