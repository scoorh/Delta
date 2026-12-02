#include <core/types.h>


static void update_position(scene::camera_t &camera, const math::matrix4x4_t &rotation, f32 delta_time);
static void update_zoom(scene::camera_t &camera, const math::matrix4x4_t &rotation, f32 delta_time);


namespace scene::camera
{
    void move_left(input::key_t, input::key_state_t, const f32 value, f32, void* user_data)
    {
        const auto camera = (camera_t*)user_data;
        camera->_.right -= value;
    }


    void move_right(input::key_t, input::key_state_t, const f32 value, f32, void* user_data)
    {
        const auto camera = (camera_t*)user_data;
        camera->_.right += value;
    }


    void move_forward(input::key_t, input::key_state_t, const f32 value, f32, void* user_data)
    {
        const auto camera = (camera_t*)user_data;
        camera->_.forward += value;
    }


    void move_backward(input::key_t, input::key_state_t, const f32 value, f32, void* user_data)
    {
        const auto camera = (camera_t*)user_data;
        camera->_.forward -= value;
    }


    void rotate_up(const input::key_t, input::key_state_t, const f32 value, f32, void* user_data)
    {
        const auto camera = (camera_t*)user_data;
        if (camera->rotation_enable_key &&
            !input::current_key_status[camera->rotation_enable_key])
            return;

        constexpr f32 radians_per_mouse_count = 0.0025f;
        const f32 pitch_limit = math::degree_to_radian(89.0f);
        camera->_.pitch = math::clamp(camera->_.pitch + value * radians_per_mouse_count, -pitch_limit, pitch_limit);
        camera->rotation = math::quaternion::from_euler(camera->_.pitch, camera->_.yaw, 0.0f);
    }


    void rotate_right(const input::key_t, input::key_state_t, const f32 value, f32, void* user_data)
    {
        const auto camera = (camera_t*)user_data;
        if (camera->rotation_enable_key &&
            !input::current_key_status[camera->rotation_enable_key])
            return;

        constexpr f32 radians_per_mouse_count = 0.0025f;
        camera->_.yaw = math::fmod(camera->_.yaw + value * radians_per_mouse_count, math::two_pi);
        camera->rotation = math::quaternion::from_euler(camera->_.pitch, camera->_.yaw, 0.0f);
    }


    void zoom(input::key_t, input::key_state_t, const f32 value, f32, void* user_data)
    {
        const auto camera = (camera_t*)user_data;
        assert(math::is_finite(value));
        constexpr f32 boom_step = 0.5f;
        const f32 target = math::clamp(camera->_.target_boom_length, camera->min_boom_length, camera->max_boom_length);
        camera->_.target_boom_length = math::clamp(target - value * boom_step, camera->min_boom_length, camera->max_boom_length);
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
    if (camera._.right != 0.0f || camera._.forward != 0.0f)
    {
        constexpr f32 move_speed = 4.0f;
        const auto& forward = rotation.columns[2];
        const auto direction = math::vector4::normalize(rotation.columns[0] * camera._.right +
                                                        forward * camera._.forward);
        camera.position += direction * (move_speed * delta_time);
        camera._.forward = 0.0f;
        camera._.right = 0.0f;
    }
}


static void update_zoom(scene::camera_t &camera, const math::matrix4x4_t &rotation, const f32 delta_time)
{
    assert(math::is_finite(delta_time) && delta_time >= 0.0f);
    assert(math::is_finite(camera.min_boom_length) && camera.min_boom_length >= 0.0f);
    assert(math::is_finite(camera.max_boom_length) && camera.max_boom_length >= camera.min_boom_length);

    camera._.target_boom_length = math::clamp(camera._.target_boom_length, camera.min_boom_length, camera.max_boom_length);
    if (delta_time == 0.0f || camera.boom_length == camera._.target_boom_length)
        return;

    const auto& forward = rotation.columns[2];
    constexpr f32 zoom_response = 16.0f;
    constexpr f32 snap_distance = 0.001f;
    const f32 remaining = camera._.target_boom_length - camera.boom_length;
    const f32 blend = -math::expm1(-zoom_response * delta_time);
    f32 next_length = camera.boom_length + remaining * blend;
    if (math::abs(camera._.target_boom_length - next_length) <= snap_distance)
        next_length = camera._.target_boom_length;
    next_length = math::clamp(next_length, camera.min_boom_length, camera.max_boom_length);

    camera.position += forward * (camera.boom_length - next_length);
    camera.boom_length = next_length;
}
