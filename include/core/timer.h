#pragma once


// ==================================================
// timer constants
// ==================================================
namespace timer
{
    constexpr u32 physics_steps_per_second = 60;
    constexpr f32 physics_step_seconds = 1.0f / physics_steps_per_second;
    constexpr u32 max_physics_steps = 8;
    constexpr f64 max_delta_seconds = 0.25;
}


// ==================================================
// timer variables
// ==================================================
namespace timer
{
    inline s64 previous_tick = 0;
    inline f64 seconds_per_tick = 0.0;
}


// ==================================================
// timer functions
// ==================================================
namespace timer
{
    void initialize();

    f32 tick();
    u64 physics_step_count();
    f32 physics_alpha();
}
