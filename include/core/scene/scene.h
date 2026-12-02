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
        f32 min_boom_length = 0.5f;
        f32 max_boom_length = 20.0f;
        f32 boom_length = 2.0f;
        f32 target_boom_length = boom_length;
        struct
        {
            input::key_t rotation_key;
            f32 right = 0.0f;
            f32 forward = 0.0f;
            f32 pitch = 0.0f;
            f32 yaw = 0.0f;
        } current_movement;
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
    inline camera_t main_camera = {};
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


// ==================================================
// camera functions
// ==================================================
namespace scene::camera
{
    void update(camera_t &camera, f32 delta_time);

    void move_left(input::key_t key, input::key_state_t, f32 value, f32 delta_time, void* user_data);
    void move_right(input::key_t key, input::key_state_t, f32 value, f32 delta_time, void* user_data);
    void move_forward(input::key_t key, input::key_state_t, f32 value, f32 delta_time, void* user_data);
    void move_backward(input::key_t key, input::key_state_t, f32 value, f32 delta_time, void* user_data);
    void rotate_up(input::key_t key, input::key_state_t, f32 value, f32, void* user_data);
    void rotate_right(input::key_t key, input::key_state_t, f32 value, f32, void* user_data);
    void zoom(input::key_t, input::key_state_t, f32 value, f32, void* user_data);
}
