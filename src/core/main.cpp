#include <core/types.h>


int main()
{
    settings::initialize();
    memory::initialize();
    dll::initialize();
    renderer::initialize();
    input::initialize();


    file::resource_package::load_everything("data/startup.package");
    scene::camera.near_z = 0.1f;
    scene::camera.far_z = 1000.0f;
    scene::camera.fov = math::degree_to_radian(60.0f);
    scene::camera.position = {{0.0f, 4.0f, -2.0f, 0.0f}};
    scene::camera.rotation = math::quaternion::from_euler(0, 0, 0);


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
