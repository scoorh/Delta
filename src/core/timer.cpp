#include <core/types.h>


namespace timer
{
    static u64 counter_frequency = 0;
    static u64 physics_tick_remainder = 0;
    static u64 physics_steps_this_frame = 0;


    void initialize()
    {
        LARGE_INTEGER frequency;
        if (!QueryPerformanceFrequency(&frequency))
        {
            logger::critical_error(logger::code::query_performance_frequency, (u32)GetLastError());
            return;
        }

        LARGE_INTEGER current_tick;
        if (!QueryPerformanceCounter(&current_tick))
        {
            logger::critical_error(logger::code::query_performance_counter, (u32)GetLastError());
            return;
        }

        seconds_per_tick = 1.0 / static_cast<f64>(frequency.QuadPart);
        counter_frequency = static_cast<u64>(frequency.QuadPart);
        previous_tick = current_tick.QuadPart;
        physics_tick_remainder = 0;
        physics_steps_this_frame = 0;
    }


    f32 tick()
    {
        assert(seconds_per_tick > 0.0);
        assert(counter_frequency > 0);

        physics_steps_this_frame = 0;

        if (counter_frequency == 0)
            return 0.0f;


        LARGE_INTEGER current_tick;
        if (!QueryPerformanceCounter(&current_tick))
        {
            logger::error(logger::code::query_performance_counter, (u32)GetLastError());
            return 0.0f;
        }

        const s64 tick_difference = current_tick.QuadPart - previous_tick;
        previous_tick = current_tick.QuadPart;

        if (tick_difference < 0)
            return 0.0f;

        u64 elapsed_ticks = static_cast<u64>(tick_difference);

        const u64 max_elapsed_ticks = static_cast<u64>(counter_frequency * max_delta_seconds);

        if (elapsed_ticks > max_elapsed_ticks)
            elapsed_ticks = max_elapsed_ticks;

        const u64 scaled_ticks = physics_tick_remainder + elapsed_ticks * physics_steps_per_second;
        physics_steps_this_frame = scaled_ticks / counter_frequency;
        physics_tick_remainder = scaled_ticks % counter_frequency;

        if (physics_steps_this_frame > max_physics_steps)
            physics_steps_this_frame = max_physics_steps;

        return static_cast<f32>(static_cast<f64>(elapsed_ticks) * seconds_per_tick);
    }


    u64 physics_step_count()
    {
        return physics_steps_this_frame;
    }


    f32 physics_alpha()
    {
        if (counter_frequency == 0)
            return 0.0f;

        return static_cast<f32>(static_cast<f64>(physics_tick_remainder) / static_cast<f64>(counter_frequency));
    }
}
