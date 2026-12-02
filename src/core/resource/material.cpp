#include <core/types.h>


static b8 create(resource::material_t& material, const resource::material::setup_t& setup);


namespace resource::material
{
    material_t* create(const setup_t& setup)
    {
        auto material = find(setup.id);
        if (material)
            return material;


        material = memory::resource_pool::allocate<material_t>(materials, setup.id);
        if (!material)
        {
            logger::error(logger::code::allocate_from_material_resource_pool, setup.id);
            return nullptr;
        }


        material->color = setup.color;
        material->shadow_tint = setup.shadow_tint;
        material->shadow_threshold = setup.shadow_threshold;
        material->shadow_softness = setup.shadow_softness;
        material->outline_color = setup.outline_color;
        material->outline_depth_softness = setup.outline_depth_softness;
        material->outline_depth_threshold = setup.outline_depth_threshold;
        material->outline_priority = setup.outline_priority;
        material->outline_group = setup.outline_group;
        material->descriptor_index = (u16) memory::resource_pool::get_index(materials, material);


        if (!::create(*material, setup))
        {
            destroy(*material);
            return nullptr;
        }


        return material;
    }


    void destroy(material_t& material)
    {
        memory::resource_pool::free(materials, &material);
    }


    material_t* find(const u16 id)
    {
        return memory::resource_pool::find<material_t>(materials, id);
    }


    b8 send_to_gpu(material_t **materials, const u32 material_count)
    {
        if (material_count == 0)
            return true;


        b8 result = false;
        gpu_transfer_work_t::cmd_t cmd = {};
        shader::material_t *src;

        auto gpu_transfer_work = gpu_transfer_work::book();
        if (!gpu_transfer_work)
        {
            return false;
        }
        if (!gpu_transfer_work::begin(*gpu_transfer_work))
        {
            goto end;
        }


        cmd.memory_barrier.access_mask = VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
        cmd.memory_barrier.stage_mask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        cmd.buffer.src_size = sizeof(shader::material_t);

        for (u32 f = 0; f < renderer::frames_in_flight; ++f)
        {
            cmd.buffer.dst = renderer::frames[f].data_buffer;

            for (u32 m = 0; m < material_count; ++m)
            {
                src = resource::gpu_transfer_work::memory_pointer<resource::shader::material_t>(*gpu_transfer_work);
                src->color = materials[m]->color;
                src->shadow_tint = materials[m]->shadow_tint;
                src->shadow_threshold = materials[m]->shadow_threshold;
                src->shadow_softness = materials[m]->shadow_softness;
                src->outline_color = materials[m]->outline_color;
                src->depth_threshold_sq = shader::make_material_threshold_sq(materials[m]->outline_depth_threshold, materials[m]->outline_depth_softness);
                src->outline_group = materials[m]->outline_group;
                src->outline_priority = materials[m]->outline_priority;

                cmd.buffer.dst_offset = renderer::frames[f].data_offset.materials + materials[m]->descriptor_index * sizeof(shader::material_t);
                cmd.buffer.src_offset = resource::gpu_transfer_work::memory_offset(*gpu_transfer_work);

                gpu_transfer_work::send_buffer_cmd(*gpu_transfer_work, cmd);
            }
        }


        if (!gpu_transfer_work::submit(*gpu_transfer_work, false))
        {
            goto end;
        }

        result = true;
    end:
        gpu_transfer_work::unbook(*gpu_transfer_work);
        return result;
    }
}


static b8 create(resource::material_t& material, const resource::material::setup_t& setup)
{
    return true;
}
