#include <core/types.h>


static b8 create(resource::mesh_t &mesh, const resource::mesh::setup_t &setup);
static u32 upload_size(const resource::mesh::setup_t &setup);


namespace resource::mesh
{
    mesh_t *create(const setup_t &setup)
    {
        mesh_t *mesh = find(setup.id);
        if (mesh)
            return mesh;


        mesh = memory::resource_pool::allocate<mesh_t>(meshes, setup.id);
        if (!mesh)
        {
            logger::error(logger::code::allocate_from_mesh_resource_pool, setup.id);
            return nullptr;
        }


        if (!::create(*mesh, setup))
        {
            destroy(*mesh);
            return nullptr;
        }


        return mesh;
    }


    void destroy(mesh_t &mesh)
    {
        //TODO:  free space to buffers if != nullptr
        memory::resource_pool::free(meshes, &mesh);
    }


    mesh_t *find(const u16 id)
    {
        return memory::resource_pool::find<mesh_t>(meshes, id);
    }


    u32 send_to_gpu(mesh_t **mesh, const u32 mesh_count, setup_t **setup, const file::base_t *file)
    {
        const u32 staging_capacity = settings::memory::gpu_transfer_work_buffer_size;
        gpu_transfer_work_t::cmd_t cmd = {};
        gpu_transfer_work_t *gpu_transfer_work = nullptr;

        u32 next_mesh = 0;
        u32 upload_end = mesh_count;
        while (next_mesh < upload_end)
        {
            gpu_transfer_work = gpu_transfer_work::book();
            if (nullptr == gpu_transfer_work)
            {
                goto end;
            }
            if (!gpu_transfer_work::begin(*gpu_transfer_work))
            {
                goto end;
            }

            const u32 batch_start = next_mesh;
            while (next_mesh < upload_end)
            {
                const auto s = setup[next_mesh];
                const u32 size = upload_size(*s);

                if (size > staging_capacity - gpu_transfer_work->used_memory)
                {
                    if (size <= staging_capacity)
                        break;

                    --upload_end;
                    memory::swap(mesh[next_mesh], mesh[upload_end]);
                    memory::swap(setup[next_mesh], setup[upload_end]);
                    continue;
                }

                const auto m = mesh[next_mesh];
                ++next_mesh;

                file::base::move_pointer(file, s->package_data_offset);

                cmd.buffer.dst = m->position_vertex_buffer;
                cmd.buffer.dst_offset = m->position_vertex_buffer_offset;
                cmd.buffer.src_offset = gpu_transfer_work->used_memory;
                cmd.buffer.src_size = s->vertex_count * s->position_vertex_size;
                cmd.memory_barrier.access_mask = VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
                cmd.memory_barrier.stage_mask = VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT;
                gpu_transfer_work::send_buffer_cmd(*gpu_transfer_work, cmd);
                file::base::read_binary(file, gpu_transfer_work->src_memory + cmd.buffer.src_offset, cmd.buffer.src_size);

                cmd.buffer.dst = m->attribute_vertex_buffer;
                cmd.buffer.dst_offset = m->attribute_vertex_buffer_offset;
                cmd.buffer.src_offset = gpu_transfer_work->used_memory;
                cmd.buffer.src_size = s->vertex_count * s->attribute_vertex_size;
                cmd.memory_barrier.access_mask = VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
                cmd.memory_barrier.stage_mask = VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT;
                gpu_transfer_work::send_buffer_cmd(*gpu_transfer_work, cmd);
                file::base::read_binary(file, gpu_transfer_work->src_memory + cmd.buffer.src_offset, cmd.buffer.src_size);

                cmd.buffer.dst = m->index_buffer;
                cmd.buffer.dst_offset = m->index_buffer_offset;
                cmd.buffer.src_offset = gpu_transfer_work->used_memory;
                cmd.buffer.src_size = s->index_count * s->index_size;
                cmd.memory_barrier.access_mask = VK_ACCESS_2_INDEX_READ_BIT;
                cmd.memory_barrier.stage_mask = VK_PIPELINE_STAGE_2_INDEX_INPUT_BIT;
                gpu_transfer_work::send_buffer_cmd(*gpu_transfer_work, cmd);
                file::base::read_binary(file, gpu_transfer_work->src_memory + cmd.buffer.src_offset, cmd.buffer.src_size);
            }

            if (next_mesh != batch_start && !gpu_transfer_work::submit(*gpu_transfer_work, false))
            {
                next_mesh = batch_start;
                goto end;
            }
            gpu_transfer_work::unbook(*gpu_transfer_work);
            gpu_transfer_work = nullptr;
        }
    end:
        if (gpu_transfer_work)
            gpu_transfer_work::unbook(*gpu_transfer_work);
        return next_mesh;
    }
}


static u32 upload_size(const resource::mesh::setup_t &setup)
{
    return setup.vertex_count * setup.position_vertex_size +
           setup.vertex_count * setup.attribute_vertex_size +
           setup.index_count * setup.index_size;
}


static b8 create(resource::mesh_t &mesh, const resource::mesh::setup_t &setup)
{
    assert(setup.index_size > 0);
    assert(setup.position_vertex_size > 0);
    assert(setup.attribute_vertex_size > 0);
    resource::buffer_t *index_buffer = resource::buffer::find(setup.index_buffer_id);
    resource::buffer_t *position_vertex_buffer = resource::buffer::find(setup.position_vertex_buffer_id);
    resource::buffer_t *attribute_vertex_buffer = resource::buffer::find(setup.attribute_vertex_buffer_id);

    if (!index_buffer)
    {
        logger::error(logger::code::missing_index_buffer, setup.index_buffer_id);
        return false;
    }
    if (!position_vertex_buffer)
    {
        logger::error(logger::code::missing_position_vertex_buffer, setup.position_vertex_buffer_id);
        return false;
    }
    if (!attribute_vertex_buffer)
    {
        logger::error(logger::code::missing_attribute_vertex_buffer, setup.attribute_vertex_buffer_id);
        return false;
    }

    if (index_buffer->data_stride != setup.index_size)
    {
        logger::error(logger::code::mesh_buffer_stride_mismatch, setup.index_buffer_id);
        return false;
    }
    if (position_vertex_buffer->data_stride != setup.position_vertex_size)
    {
        logger::error(logger::code::mesh_buffer_stride_mismatch, setup.position_vertex_buffer_id);
        return false;
    }
    if (attribute_vertex_buffer->data_stride != setup.attribute_vertex_size)
    {
        logger::error(logger::code::mesh_buffer_stride_mismatch, setup.attribute_vertex_buffer_id);
        return false;
    }

    mesh.index_buffer = index_buffer->handle;
    mesh.position_vertex_buffer = position_vertex_buffer->handle;
    mesh.attribute_vertex_buffer = attribute_vertex_buffer->handle;
    const u32 index_offset = index_buffer->used;
    const u32 position_offset = position_vertex_buffer->used;
    const u32 attribute_offset = attribute_vertex_buffer->used;
    mesh.position_vertex_ssbo_idx = position_vertex_buffer->descriptor_index;
    mesh.attribute_vertex_ssbo_idx = attribute_vertex_buffer->descriptor_index;

    mesh.vertex_count = setup.vertex_count;
    mesh.index_count = setup.index_count;
    mesh.first_index = index_buffer->used / setup.index_size;
    mesh.first_vertex = position_vertex_buffer->used / setup.position_vertex_size;

    if (!resource::buffer::reserve_space(*index_buffer, setup.index_size * setup.index_count, mesh.index_buffer_offset))
    {
        logger::error(logger::code::reserve_index_buffer_space, setup.index_buffer_id);
        goto failure;
    }
    if (!resource::buffer::reserve_space(*position_vertex_buffer, setup.position_vertex_size * setup.vertex_count, mesh.position_vertex_buffer_offset))
    {
        logger::error(logger::code::reserve_position_vertex_buffer_space, setup.position_vertex_buffer_id);
        goto failure;
    }
    if (!resource::buffer::reserve_space(*attribute_vertex_buffer, setup.attribute_vertex_size * setup.vertex_count, mesh.attribute_vertex_buffer_offset))
    {
        logger::error(logger::code::reserve_attribute_vertex_buffer_space, setup.attribute_vertex_buffer_id);
        goto failure;
    }

    return true;

    failure:
    mesh.index_buffer = nullptr;
    mesh.position_vertex_buffer = nullptr;
    mesh.attribute_vertex_buffer = nullptr;
    resource::buffer::reset_to_offset(*index_buffer, index_offset);
    resource::buffer::reset_to_offset(*position_vertex_buffer, position_offset);
    resource::buffer::reset_to_offset(*attribute_vertex_buffer, attribute_offset);
    return false;
}
