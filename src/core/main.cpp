#include <core/types.h>


static b8 register_camera_controls()
{
    constexpr u8 camera_group = 0;
    constexpr input::key_state_t movement_states = input::key_pressed | input::key_held;
    constexpr struct
    {
        input::key_t key;
        input::key_state_t state_mask;
        input::PFN_callback_t callback;
    } bindings[] = {
        {input::W, movement_states, scene::camera::move_forward},
        {input::A, movement_states, scene::camera::move_left},
        {input::S, movement_states, scene::camera::move_backward},
        {input::D, movement_states, scene::camera::move_right},
        {input::mouse_move_x, input::key_changed, scene::camera::rotate_right},
        {input::mouse_move_y, input::key_changed, scene::camera::rotate_up},
        {input::mouse_scroll_y, input::key_changed, scene::camera::zoom},
    };

    for (const auto& binding : bindings)
    {
        if (!input::register_trigger(binding.key, camera_group, binding.key, binding.state_mask, &scene::main_camera, binding.callback, true))
            return false;
    }
    return true;
}


int main()
{
    settings::initialize();
    memory::initialize();
    dll::initialize();
    renderer::initialize();
    input::initialize();


    if (!file::resource_package::load_everything("data/startup.package"))
        return 2;


    scene::main_camera.near_z = 0.1f;
    scene::main_camera.far_z = 1000.0f;
    scene::main_camera.fov = math::degree_to_radian(60.0f);
    scene::main_camera.position = {{0.0f, 4.0f, -2.0f, 0.0f}};
    scene::main_camera.rotation = math::quaternion::from_euler(0, 0, 0);
    scene::main_camera.current_movement.rotation_key = input::mouse_right;
    scene::main_camera.min_boom_length = 2.0f;
    scene::main_camera.max_boom_length = 20.0f;
    scene::main_camera.boom_length = 5.0f;
    scene::main_camera.target_boom_length = 5.0f;

    if (!register_camera_controls())
        return 1;


    window::show();
    timer::initialize();


    while (true)
    {
        if (window::process_message())
            break;

        const f32 delta_time = timer::tick();
        const u64 physics_steps = timer::physics_step_count();


        input::process_input(delta_time);

        for (u64 i = 0; i < physics_steps; ++i)
        {
            constexpr f32 dt = timer::physics_step_seconds;
            scene::fixed_update(dt);
            //physics::step(dt);
        }
        scene::update(delta_time);
        renderer::draw_frame(delta_time, timer::physics_alpha());
    }

    return 0;
}
