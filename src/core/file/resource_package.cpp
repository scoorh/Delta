#include <core/types.h>


namespace file::resource_package
{
    void validate_core_package_load()
    {
        struct _test_t
        {
            union
            {
                void* ptr;
                resource::pipeline_t* pipeline;
                resource::image_sampler_t* sampler;
            };
            u16 id;
            logger::code error;
        };
        constexpr u32 pc = 10;
        _test_t t[pc];

        t[0] = { .ptr = nullptr, .id = metadata::resource_package::mesh_culling_pipeline_id, .error = logger::code::missing_pipeline };
        t[1] = { .ptr = nullptr, .id = metadata::resource_package::light_accumulator_pipeline_id, .error = logger::code::missing_pipeline };
        t[2] = { .ptr = nullptr, .id = metadata::resource_package::light_preparation_pipeline_id, .error = logger::code::missing_pipeline };
        t[3] = { .ptr = nullptr, .id = metadata::resource_package::light_cluster_compaction_pipeline_id, .error = logger::code::missing_pipeline };
        t[4] = { .ptr = nullptr, .id = metadata::resource_package::light_slice_culling_pipeline_id, .error = logger::code::missing_pipeline };
        t[5] = { .ptr = nullptr, .id = metadata::resource_package::light_tile_culling_pipeline_id, .error = logger::code::missing_pipeline };
        t[6] = { .ptr = nullptr, .id = metadata::resource_package::draw_character_pipeline_id, .error = logger::code::missing_pipeline };
        t[7] = { .ptr = nullptr, .id = metadata::resource_package::outer_mesh_outline_pipeline_id, .error = logger::code::missing_pipeline };

        t[8] = { .ptr = nullptr, .id = metadata::resource_package::linear_linear_linear_sampler_id, .error = logger::code::missing_sampler };
        t[9] = { .ptr = nullptr, .id = metadata::resource_package::nearest_nearest_nearest_sampler_id, .error = logger::code::missing_sampler };

        for (u32 i = 0; i < pc; ++i)
        {
            switch (t[i].error)
            {
                case logger::code::missing_sampler:
                    t[i].ptr = resource::image_sampler::find(t[i].id);
                    break;

                case logger::code::missing_pipeline:
                    t[i].ptr = resource::pipeline::find(t[i].id);
                    break;

                default:
                    continue;
            }

            if (t[i].ptr == nullptr)
                logger::critical_error(t[i].error, t[i].id);
        }
    }


    b8 open(resource_package_t *f, const c8 *filename)
    {
        if (!base::open(&f->base, filename, "rb"))
        {
            logger::error(logger::code::open_resource_package, filename);
            return false;
        }

        f->header = {};
        base::read_binary(&f->base, &f->header, sizeof(f->header));
        const u32 setup_offsets[] = {
            f->header.buffer_setup_offset,
            f->header.mesh_setup_offset,
            f->header.image_setup_offset,
            f->header.image_sampler_setup_offset,
            f->header.material_setup_offset,
            f->header.shader_setup_offset,
            f->header.pipeline_setup_offset,
        };
        for (const u32 offset : setup_offsets)
        {
            if (offset >= sizeof(f->header) && offset % resource_package_alignment == 0)
                continue;
            base::close(&f->base);
            logger::error(logger::code::open_resource_package, filename);
            return false;
        }

        return true;
    }


    void close(resource_package_t *f)
    {
        base::close(&f->base);
    }


    b8 load_everything(const c8 *filename)
    {
        resource_package_t f;

        if (!open(&f, filename))
            return false;

        const b8 result = load_all_shaders(&f) &&
                          load_all_pipelines(&f) &&
                          load_all_buffers(&f) &&
                          load_all_image_samplers(&f) &&
                          load_all_meshes(&f) &&
                          load_all_images(&f) &&
                          load_all_materials(&f);

        //TODO:  destroy shader modules ?

        close(&f);

        return result;
    }


    b8 load_all_shaders(const resource_package_t *f)
    {
        if (!f->header.shader_count)
            return true;

        b8 result = true;


        const auto setup_array = memory::allocate_from_temporary_block_1<resource::shader::setup_t>(f->header.shader_count);
        auto spirv_code = memory::allocate_from_temporary_block_1<u32>(1);

        base::move_pointer(&f->base, f->header.shader_setup_offset);
        base::read_binary(&f->base, setup_array, sizeof(resource::shader::setup_t) * f->header.shader_count);

        for (u32 i = 0; i < f->header.shader_count; ++i)
        {
            const auto setup = &setup_array[i];

            base::move_pointer(&f->base, setup->package_data_offset);
            base::read_binary(&f->base, spirv_code, setup->code_size);

            if (!resource::shader::create(*setup, spirv_code))
                result = false;
        }

        memory::reset_temporary_block_1();

        return result;
    }


    b8 load_all_pipelines(const resource_package_t *f)
    {
        if (!f->header.pipeline_count)
            return true;

        b8 result = true;


        const auto setup_array = memory::allocate_from_temporary_block_1<resource::pipeline::setup_t>(f->header.pipeline_count);
        VkShaderModule shader_module_array[2];

        base::move_pointer(&f->base, f->header.pipeline_setup_offset);
        base::read_binary(&f->base, setup_array, sizeof(resource::pipeline::setup_t) * f->header.pipeline_count);

        for (u32 i = 0; i < f->header.pipeline_count; ++i)
        {
            const auto setup = &setup_array[i];

            if (setup->is_compute)
            {
                shader_module_array[0] = resource::shader::find_module(setup->compute_shader_id);
            }
            else
            {
                shader_module_array[0] = resource::shader::find_module(setup->vertex_shader_id);
                shader_module_array[1] = resource::shader::find_module(setup->fragment_shader_id);
            }

            if (!resource::pipeline::create(*setup, shader_module_array))
                result = false;
        }

        memory::reset_temporary_block_1();

        return result;
    }


    b8 load_all_buffers(const resource_package_t *f)
    {
        if (!f->header.buffer_count)
            return true;

        b8 result = true;


        const auto setup_array = memory::allocate_from_temporary_block_1<resource::buffer::setup_t>(f->header.buffer_count);

        base::move_pointer(&f->base, f->header.buffer_setup_offset);
        base::read_binary(&f->base, setup_array, sizeof(resource::buffer::setup_t) * f->header.buffer_count);

        for (u32 i = 0; i < f->header.buffer_count; ++i)
        {
            const auto setup = &setup_array[i];

            if (!resource::buffer::create(*setup))
                result = false;
        }

        memory::reset_temporary_block_1();

        return result;
    }


    b8 load_all_meshes(const resource_package_t *f)
    {
        if (!f->header.mesh_count)
            return true;

        b8 result = true;


        const auto setup_array = memory::allocate_from_temporary_block_1<resource::mesh::setup_t>(f->header.mesh_count);
        const auto created_meshes = memory::allocate_from_temporary_block_1<resource::mesh_t *>(f->header.mesh_count);
        auto **created_meshes_setups = memory::allocate_from_temporary_block_1<resource::mesh::setup_t *>(f->header.mesh_count);
        u32 created_meshes_count = 0;

        base::move_pointer(&f->base, f->header.mesh_setup_offset);
        base::read_binary(&f->base, setup_array, sizeof(resource::mesh::setup_t) * f->header.mesh_count);

        for (u32 i = 0; i < f->header.mesh_count; ++i)
        {
            const auto setup = &setup_array[i];
            auto mesh = resource::mesh::find(setup->id);
            if (mesh)
                continue;

            mesh = resource::mesh::create(*setup);
            if (!mesh)
            {
                result = false;
                continue;
            }

            created_meshes[created_meshes_count] = mesh;
            created_meshes_setups[created_meshes_count] = setup;
            ++created_meshes_count;
        }

        u32 failure_at = resource::mesh::send_to_gpu(created_meshes, created_meshes_count, created_meshes_setups, &f->base);
        if (failure_at < created_meshes_count)
        {
            result = false;
            for (u32 i = failure_at; i < created_meshes_count; ++i)
            {
                logger::error(logger::code::mesh_gpu_upload_failed, (u32)created_meshes_setups[i]->id);
                resource::mesh::destroy(*created_meshes[i]);
            }
        }

        memory::reset_temporary_block_1();

        return result;
    }


    b8 load_all_images(const resource_package_t *f)
    {
        if (!f->header.image_count)
            return true;

        b8 result = true;


        const auto setup_array = memory::allocate_from_temporary_block_1<resource::image::setup_t>(f->header.image_count);
        const auto created_images = memory::allocate_from_temporary_block_1<resource::image_t *>(f->header.image_count);
        auto **created_images_setups = memory::allocate_from_temporary_block_1<resource::image::setup_t *>(f->header.image_count);
        u32 created_image_count = 0;

        base::move_pointer(&f->base, f->header.image_setup_offset);
        base::read_binary(&f->base, setup_array, sizeof(resource::image::setup_t) * f->header.image_count);

        for (u32 i = 0; i < f->header.image_count; ++i)
        {
            const auto setup = &setup_array[i];
            auto image = resource::image::find(setup->id);
            if (image)
                continue;

            image = resource::image::create(*setup);
            if (!image)
            {
                result = false;
                continue;
            }

            created_images[created_image_count] = image;
            created_images_setups[created_image_count] = setup;
            ++created_image_count;
        }

        u32 failure_at = resource::image::send_to_gpu(created_images, created_image_count, created_images_setups, &f->base);
        if (failure_at < created_image_count)
        {
            result = false;
            for (u32 i = failure_at; i < created_image_count; ++i)
            {
                resource::image::destroy(*created_images[i]);
            }
        }

        memory::reset_temporary_block_1();

        return result;
    }


    b8 load_all_image_samplers(const resource_package_t *f)
    {
        if (!f->header.image_sampler_count)
            return true;

        b8 result = true;


        const auto setup_array = memory::allocate_from_temporary_block_1<resource::image_sampler::setup_t>(f->header.image_sampler_count);

        base::move_pointer(&f->base, f->header.image_sampler_setup_offset);
        base::read_binary(&f->base, setup_array, sizeof(resource::image_sampler::setup_t) * f->header.image_sampler_count);

        for (u32 i = 0; i < f->header.image_sampler_count; ++i)
        {
            const auto setup = &setup_array[i];

            if (!resource::image_sampler::create(*setup))
                result = false;
        }

        memory::reset_temporary_block_1();

        return result;
    }


    b8 load_all_materials(const resource_package_t *f)
    {
        if (!f->header.material_count)
            return true;

        b8 result = true;


        const auto setup_array = memory::allocate_from_temporary_block_1<resource::material::setup_t>(f->header.material_count);
        const auto created_materials = memory::allocate_from_temporary_block_1<resource::material_t *>(f->header.material_count);
        u32 created_material_count = 0;

        base::move_pointer(&f->base, f->header.material_setup_offset);
        base::read_binary(&f->base, setup_array, sizeof(resource::material::setup_t) * f->header.material_count);

        for (u32 i = 0; i < f->header.material_count; ++i)
        {
            const auto setup = &setup_array[i];
            auto material = resource::material::find(setup->id);
            if (material)
                continue;

            material = resource::material::create(*setup);
            if (!material)
            {
                result = false;
                continue;
            }

            created_materials[created_material_count] = material;
            ++created_material_count;
        }

        if (!resource::material::send_to_gpu(created_materials, created_material_count))
        {
            result = false;
            for (u32 i = 0; i < created_material_count; ++i)
            {
                resource::material::destroy(*created_materials[i]);
            }
        }

        memory::reset_temporary_block_1();

        return result;
    }
}
