#include <core/types.h>


static void update_position(scene::camera_t &camera, const math::matrix4x4_t &rotation, f32 delta_time);
static void update_zoom(scene::camera_t &camera, const math::matrix4x4_t &rotation, f32 delta_time);


namespace scene::camera
{
    void move_left(input::key_t, input::key_state_t, const f32 value, f32, void* user_data)
    {
        const auto camera = (camera_t*)user_data;
        camera->current_movement.right -= value;
    }


    void move_right(input::key_t, input::key_state_t, const f32 value, f32, void* user_data)
    {
        const auto camera = (camera_t*)user_data;
        camera->current_movement.right += value;
    }


    void move_forward(input::key_t, input::key_state_t, const f32 value, f32, void* user_data)
    {
        const auto camera = (camera_t*)user_data;
        camera->current_movement.forward += value;
    }


    void move_backward(input::key_t, input::key_state_t, const f32 value, f32, void* user_data)
    {
        const auto camera = (camera_t*)user_data;
        camera->current_movement.forward -= value;
    }


    void rotate_up(const input::key_t, input::key_state_t, const f32 value, f32, void* user_data)
    {
        const auto camera = (camera_t*)user_data;
        if (camera->current_movement.rotation_key &&
            !input::current_key_status[camera->current_movement.rotation_key])
            return;

        constexpr f32 radians_per_mouse_count = 0.0025f;
        const f32 pitch_limit = math::degree_to_radian(89.0f);
        camera->current_movement.pitch = math::clamp(camera->current_movement.pitch + value * radians_per_mouse_count, -pitch_limit, pitch_limit);
        camera->rotation = math::quaternion::from_euler(camera->current_movement.pitch, camera->current_movement.yaw, 0.0f);
    }


    void rotate_right(const input::key_t, input::key_state_t, const f32 value, f32, void* user_data)
    {
        const auto camera = (camera_t*)user_data;
        if (camera->current_movement.rotation_key &&
            !input::current_key_status[camera->current_movement.rotation_key])
            return;

        constexpr f32 radians_per_mouse_count = 0.0025f;
        camera->current_movement.yaw = math::fmod(camera->current_movement.yaw + value * radians_per_mouse_count, math::two_pi);
        camera->rotation = math::quaternion::from_euler(camera->current_movement.pitch, camera->current_movement.yaw, 0.0f);
    }


    void zoom(input::key_t, input::key_state_t, const f32 value, f32, void* user_data)
    {
        const auto camera = (camera_t*)user_data;
        assert(math::is_finite(value));
        constexpr f32 boom_step = 0.5f;
        const f32 target = math::clamp(camera->target_boom_length, camera->min_boom_length, camera->max_boom_length);
        camera->target_boom_length = math::clamp(target - value * boom_step, camera->min_boom_length, camera->max_boom_length);
    }


    void update(camera_t &camera, const f32 delta_time)
    {
        const auto rotation = math::matrix4x4::rotation(camera.rotation);
        update_position(camera, rotation, delta_time);
        update_zoom(camera, rotation, delta_time);
    }
}


static void update_position(scene::camera_t &camera, const math::matrix4x4_t &rotation, const f32 delta_time)
{
    if (camera.current_movement.right != 0.0f || camera.current_movement.forward != 0.0f)
    {
        constexpr f32 move_speed = 4.0f;
        const auto& forward = rotation.columns[2];
        const auto direction = math::vector4::normalize(rotation.columns[0] * camera.current_movement.right +
                                                        forward * camera.current_movement.forward);
        camera.position += direction * (move_speed * delta_time);
        camera.current_movement.forward = 0.0f;
        camera.current_movement.right = 0.0f;
    }
}


static void update_zoom(scene::camera_t &camera, const math::matrix4x4_t &rotation, const f32 delta_time)
{
    assert(math::is_finite(delta_time) && delta_time >= 0.0f);
    assert(math::is_finite(camera.min_boom_length) && camera.min_boom_length >= 0.0f);
    assert(math::is_finite(camera.max_boom_length) && camera.max_boom_length >= camera.min_boom_length);

    camera.target_boom_length = math::clamp(camera.target_boom_length, camera.min_boom_length, camera.max_boom_length);
    if (delta_time == 0.0f || camera.boom_length == camera.target_boom_length)
        return;

    const auto& forward = rotation.columns[2];
    constexpr f32 zoom_response = 16.0f;
    constexpr f32 snap_distance = 0.001f;
    const f32 remaining = camera.target_boom_length - camera.boom_length;
    const f32 blend = -math::expm1(-zoom_response * delta_time);
    f32 next_length = camera.boom_length + remaining * blend;
    if (math::abs(camera.target_boom_length - next_length) <= snap_distance)
        next_length = camera.target_boom_length;
    next_length = math::clamp(next_length, camera.min_boom_length, camera.max_boom_length);

    camera.position += forward * (camera.boom_length - next_length);
    camera.boom_length = next_length;
}
