#include <core/types.h>


namespace scene
{
    void fixed_update(const f32 fixed_delta_time)
    {

    }


    void update(const f32 delta_time)
    {
        camera::update(main_camera, delta_time);
    }
}