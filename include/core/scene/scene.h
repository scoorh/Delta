#pragma once
#include "core/memory.h"


// ==================================================
// scene types
// ==================================================
namespace scene
{
    // ==================================================
    // camera
    // ==================================================
    struct camera_t
    {
        math::vector4_t position;
        math::quaternion_t rotation;
        f32 near_z;
        f32 far_z;
        f32 fov;
    };


    // ==================================================
    // light
    // ==================================================
    struct light_t
    {

    };
}


// ==================================================
// scene variables
// ==================================================
namespace scene
{
    inline camera_t camera = {};
    inline u32 directional_light_count = 0;
    inline memory::resource_pool_id16_t lights = {};
}


// ==================================================
// scene functions
// ==================================================
namespace scene
{
    void fixed_update(f32 fixed_delta_time);
    void update(f32 delta_time);

    inline u32 light_count() { return memory::resource_pool::max_used(lights); }
    inline u32 max_light_count() { return memory::resource_pool::size(lights); }
}