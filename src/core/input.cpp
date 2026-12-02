#include <core/types.h>


static void get_key_changes();
static void execute_input_triggers(f32 delta_time);
static void register_mouse();


namespace input
{
    void initialize()
    {
        register_mouse();
    }


    void process_input(const f32 delta_time)
    {
        assert(math::is_finite(delta_time) && delta_time >= 0.0f);
        get_key_changes();
        execute_input_triggers(delta_time);
    }


    b8 register_trigger(const u16 id, const u8 group_id, const key_t key, const key_state_t state_mask, void* user_data, const PFN_callback_t callback, const b8 enabled)
    {
        constexpr key_state_t valid_states = key_idle | key_pressed | key_released | key_held | key_changed;
        assert(state_mask != 0);
        assert(group_id < sizeof(disabled_trigger_groups) * 8);
        assert(key < key_count);
        assert((state_mask & valid_states) == state_mask);
        assert(callback != nullptr);
        if (group_id >= sizeof(disabled_trigger_groups) * 8 ||
            key >= key_count ||
            state_mask == 0 ||
            (state_mask & valid_states) != state_mask ||
            !callback)
        {
            return false;
        }
        if (memory::resource_pool::find(triggers, id))
            return false;

        auto *trigger = memory::resource_pool::allocate<trigger_t>(triggers, id);
        if (!trigger)
            return false;

        trigger->callback = callback;
        trigger->key = key;
        trigger->state_mask = state_mask;
        trigger->group_id = group_id;
        trigger->enabled = enabled;
        trigger->user_data = user_data;
        return true;
    }


    void unregister_trigger(const u16 id)
    {
        auto *trigger = memory::resource_pool::find<trigger_t>(triggers, id);
        if (!trigger)
            return;
        trigger->enabled = false;
        memory::resource_pool::free(triggers, trigger);
    }


    void clear_triggers()
    {
        memory::resource_pool::clear(triggers);
    }


    void enable_trigger_group(const u8 id, const b8 enable)
    {
        assert(id < sizeof(disabled_trigger_groups) * 8);
        if (id >= sizeof(disabled_trigger_groups) * 8)
            return;
        const u32 mask = 1u << id;
        if (enable)
            disabled_trigger_groups &= ~mask;
        else
            disabled_trigger_groups |= mask;
    }


    void enable_trigger(const u16 id, const b8 enable)
    {
        auto trigger = memory::resource_pool::find<trigger_t>(triggers, id);
        if (trigger)
        {
            trigger->enabled = enable;
        }
    }


    void set_key_state(const key_t key, const b8 down)
    {
        assert(key < keyboard_key_count);
        if (key >= keyboard_key_count)
            return;
        const b8 previous = current_key_status[key];
        if (previous == down)
            return;
        current_key_status[key] = down;
        pending_key_changes[key] |= down ? key_pressed : key_released;
    }


    void reset_state()
    {
        for (u32 i = 0; i < keyboard_key_count; ++i)
        {
            set_key_state((key_t) i, false);
        }
        mouse_delta_x = 0;
        mouse_delta_y = 0;
        mouse_scroll_delta_x = 0;
        mouse_scroll_delta_y = 0;
    }
}


static void execute_input_triggers(const f32 delta_time)
{
    for (u16 t = 0; t < memory::resource_pool::max_used(input::triggers); ++t)
    {
        const auto trigger = memory::resource_pool::get_at<input::trigger_t>(input::triggers, t);
        if (input::triggers.id[t] == memory::resource_pool::invalid_id)
            continue;
        if (!trigger->enabled)
            continue;
        if (input::disabled_trigger_groups & (1u << trigger->group_id))
            continue;

        const auto state = input::key_change[trigger->key];
        if (!(state & trigger->state_mask))
            continue;

        trigger->callback(trigger->key, state, input::key_value[trigger->key], delta_time, trigger->user_data);
    }
}


static void set_analog_input(const input::key_t key, const f32 value)
{
    assert(key >= input::keyboard_key_count && key < input::key_count);
    input::key_value[key] = value;
    input::key_change[key] = value != 0.0f
                                 ? input::key_changed
                                 : input::key_idle;
}


static void get_key_changes()
{
    for (u32 i = 0; i < input::keyboard_key_count; ++i)
    {
        const b8 down = input::current_key_status[i];
        const auto changes = input::pending_key_changes[i];
        input::key_change[i] = changes ? changes : (down ? input::key_held : input::key_idle);
        input::key_value[i] = (f32) down;
        input::pending_key_changes[i] = 0;
    }

    set_analog_input(input::mouse_move_x, (f32) input::mouse_delta_x);
    set_analog_input(input::mouse_move_y, (f32) input::mouse_delta_y);
    set_analog_input(input::mouse_scroll_x, (f32) input::mouse_scroll_delta_x / WHEEL_DELTA);
    set_analog_input(input::mouse_scroll_y, (f32) input::mouse_scroll_delta_y / WHEEL_DELTA);

    input::mouse_delta_x = 0;
    input::mouse_delta_y = 0;
    input::mouse_scroll_delta_x = 0;
    input::mouse_scroll_delta_y = 0;
}


static void register_mouse()
{
    RAWINPUTDEVICE device = {};
    device.usUsagePage = 0x01;
    device.usUsage = 0x02;
    device.dwFlags = 0;
    device.hwndTarget = renderer::window_handle;

    if (!RegisterRawInputDevices(&device, 1, sizeof(device)))
    {
        logger::critical_error(logger::code::register_mouse, (u32)GetLastError());
    }
}
