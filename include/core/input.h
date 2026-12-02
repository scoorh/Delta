#pragma once


// ==================================================
// input types
// ==================================================
namespace input
{
    // ==================================================
    // key state
    // ==================================================
    typedef u8 key_state_t;
    constexpr key_state_t key_idle     = 1 << 0;
    constexpr key_state_t key_released = 1 << 1;
    constexpr key_state_t key_pressed  = 1 << 2;
    constexpr key_state_t key_held     = 1 << 3;
    constexpr key_state_t key_changed  = 1 << 4;


    // ==================================================
    // key
    // ==================================================
    typedef u16 key_t;
    constexpr key_t mouse_left = 0x01;
    constexpr key_t mouse_right = 0x02;
    constexpr key_t mouse_middle = 0x04;
    constexpr key_t mouse_x1 = 0x05;
    constexpr key_t mouse_x2 = 0x06;
    constexpr key_t N0 = 0x30;
    constexpr key_t N1 = 0x31;
    constexpr key_t N2 = 0x32;
    constexpr key_t N3 = 0x33;
    constexpr key_t N4 = 0x34;
    constexpr key_t N5 = 0x35;
    constexpr key_t N6 = 0x36;
    constexpr key_t N7 = 0x37;
    constexpr key_t N8 = 0x38;
    constexpr key_t N9 = 0x39;
    constexpr key_t A = 0x41;
    constexpr key_t B = 0x42;
    constexpr key_t C = 0x43;
    constexpr key_t D = 0x44;
    constexpr key_t E = 0x45;
    constexpr key_t F = 0x46;
    constexpr key_t G = 0x47;
    constexpr key_t H = 0x48;
    constexpr key_t I = 0x49;
    constexpr key_t J = 0x4A;
    constexpr key_t K = 0x4B;
    constexpr key_t L = 0x4C;
    constexpr key_t M = 0x4D;
    constexpr key_t N = 0x4E;
    constexpr key_t O = 0x4F;
    constexpr key_t P = 0x50;
    constexpr key_t Q = 0x51;
    constexpr key_t R = 0x52;
    constexpr key_t S = 0x53;
    constexpr key_t T = 0x54;
    constexpr key_t U = 0x55;
    constexpr key_t V = 0x56;
    constexpr key_t W = 0x57;
    constexpr key_t X = 0x58;
    constexpr key_t Y = 0x59;
    constexpr key_t Z = 0x5A;

    constexpr key_t mouse_move_x   = 0x100;
    constexpr key_t mouse_move_y   = 0x101;
    constexpr key_t mouse_scroll_y = 0x102;
    constexpr key_t mouse_scroll_x = 0x103;

    constexpr u32 keyboard_key_count = 256;
    constexpr u32 key_count = 260;


    // ==================================================
    // trigger
    // ==================================================
    typedef void (*PFN_callback_t)(key_t key, key_state_t state, f32 value, f32 delta_time, void* user_data);

    struct trigger_t
    {
        PFN_callback_t callback;
        void* user_data;
        key_t key;
        key_state_t state_mask;
        u8 group_id;
        b8 enabled;
    };
}


// ==================================================
// input variables
// ==================================================
namespace input
{
    inline b8 current_key_status[key_count] = {};
    inline key_state_t key_change[key_count] = {};
    inline key_state_t pending_key_changes[key_count] = {};
    inline f32 key_value[key_count] = {};
    inline s32 mouse_position_x = 0;
    inline s32 mouse_position_y = 0;
    inline s32 mouse_delta_x = 0;
    inline s32 mouse_delta_y = 0;
    inline s32 mouse_scroll_delta_x = 0;
    inline s32 mouse_scroll_delta_y = 0;
    inline memory::resource_pool_id16_t triggers = {};
    inline u32 disabled_trigger_groups = 0;
}


// ==================================================
// input functions
// ==================================================
namespace input
{
    void initialize();

    void process_input(f32 delta_time);

    void set_key_state(key_t key, b8 down);
    void reset_state();

    b8 register_trigger(u16 id, u8 group_id, key_t key, key_state_t state_mask, void* user_data, PFN_callback_t callback, b8 enabled);
    void unregister_trigger(u16 id);
    void clear_triggers();

    void enable_trigger_group(u8 id, b8 enable);
    void enable_trigger(u16 id, b8 enable);
}
