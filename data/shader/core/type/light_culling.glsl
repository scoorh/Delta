#ifndef LIGHT_CULLING_GLSL
#define LIGHT_CULLING_GLSL


const uint invalid_light_offset = 0xffffffffu;
const uint max_local_light_count = 1024u;


#if defined(LIGHT_SLICE_CULLING_PIPELINE) || defined(LIGHT_TILE_CULLING_PIPELINE) || defined(LIGHT_CLUSTER_COMPACTION_PIPELINE)
layout(push_constant) uniform push_constant_t
{
    uint tile_shift;
    uint slice_count;
    uint light_count;
    uint directional_light_count;
    uvec2 resolution;
    uvec2 grid_size;
    float slice_scale;
    float slice_inverse_scale;
};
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


#if defined(LIGHT_CLUSTER_COMPACTION_PIPELINE) || defined(POST_PROCESS_PIPELINE)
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